/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file files.c
 * @brief The list of the files that a run reads, each with the SHA-256 of the bytes that were used.
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <allocator_list.h>
#include <file_stream.h>
#include <sha256.h>
#include <str_buffer.h>
#include "../include/provenance_files.h"
#include "check.h"
#include "error.h"
#include "form.h"

/**
 * The first room for the texts of a file, which grows when it has to.
 */
#define FIRST_CAPACITY 160

/**
 * The files of a run.
 */
struct provenance_files {

  /**
   * The files, each a struct provenance_file.
   *
   * @var struct allocator_list entries.
   */
  struct allocator_list entries;

  /**
   * The blocks with their texts, each a char *. One block has the four texts of a file.
   *
   * @var struct allocator_list blocks.
   */
  struct allocator_list blocks;
};

/** {@inheritdoc} */
struct provenance_files* provenance_files_create(void) {
  struct provenance_files *files = allocator_allocate_zeroed(1, sizeof(*files));
  if (files != NULL) {
    allocator_list_start(&files->entries, sizeof(struct provenance_file));
    allocator_list_start(&files->blocks, sizeof(char *));
  }
  return files;
}

/** {@inheritdoc} */
void provenance_files_destroy(struct provenance_files **files) {
  if (files == NULL || *files == NULL) {
    return;
  }
  char *const *blocks = (*files)->blocks.items;
  for (size_t i = 0; i < (*files)->blocks.count; i++) {
    allocator_free(blocks[i]);
  }
  allocator_list_free(&(*files)->blocks);
  allocator_list_free(&(*files)->entries);
  allocator_free(*files);
  *files = NULL;
}

/** {@inheritdoc} */
size_t provenance_files_count(const struct provenance_files *files) {
  return (files != NULL) ? files->entries.count : 0;
}

/** {@inheritdoc} */
const struct provenance_file* provenance_files_entries(const struct provenance_files *files) {
  return (provenance_files_count(files) > 0) ? files->entries.items : NULL;
}

/**
 * Find the text behind another one in a block.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   What stands behind its zero byte.
 */
static const char* find_next_text(const char *text) {
  size_t length = strlen(text);
  return &text[length + 1];
}

/**
 * Copy the texts of a file into one block, each with its zero byte.
 *
 * @param const struct provenance_file *file
 *   The file.
 *
 * @return char*
 *   The block: the path, the role, the SHA-256, and the note, which is empty for none. NULL without
 *   memory.
 */
static char* copy_texts(const struct provenance_file *file) {
  const char *note = (file->note != NULL) ? file->note : "";
  const char *const texts[] = {file->path, file->role, file->sha256, note};
  struct str_buffer *buffer = str_buffer_create(FIRST_CAPACITY);
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    size_t length = strlen(texts[i]);
    str_buffer_append_characters(buffer, texts[i], length + 1);
  }
  return str_buffer_finish(&buffer);
}

/**
 * Put a file behind the others of a list.
 *
 * @param struct provenance_files *files
 *   The list.
 * @param const struct provenance_file *file
 *   The file, whose texts are copied.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK or PROVENANCE_NO_MEMORY. The list has the same files as before then.
 */
static enum provenance_status append_file(struct provenance_files *files, const struct provenance_file *file) {
  char *block = copy_texts(file);
  char **block_place = (block != NULL) ? allocator_list_add(&files->blocks) : NULL;
  if (block_place == NULL) {
    allocator_free(block);
    return PROVENANCE_NO_MEMORY;
  }

  // From here on the list frees the block, also when there is no room for the file.
  *block_place = block;
  struct provenance_file *place = allocator_list_add(&files->entries);
  if (place == NULL) {
    return PROVENANCE_NO_MEMORY;
  }
  place->path = block;
  place->role = find_next_text(place->path);
  place->sha256 = find_next_text(place->role);
  place->note = find_next_text(place->sha256);
  return PROVENANCE_OK;
}

/**
 * Find a file by its path.
 *
 * @param const struct provenance_files *files
 *   The list.
 * @param const char *path
 *   The path.
 *
 * @return const struct provenance_file*
 *   The file. NULL when the list doesn't have the path.
 */
static const struct provenance_file* find_path(const struct provenance_files *files, const char *path) {
  const struct provenance_file *entries = files->entries.items;
  for (size_t i = 0; i < files->entries.count; i++) {
    if (strcmp(entries[i].path, path) == 0) {
      return &entries[i];
    }
  }
  return NULL;
}

/**
 * Refuse a list that is NULL. There was most often no memory for it, and a program that overlooked
 * this would write a record without its files.
 *
 * @param struct provenance_error *error
 *   Receives the reason. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_BAD_ARGUMENT.
 */
static enum provenance_status refuse_missing_list(struct provenance_error *error) {
  return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_LIST});
}

/** {@inheritdoc} */
enum provenance_status provenance_files_add(struct provenance_files *files, const struct provenance_file *file, struct provenance_error *error) {
  if (files == NULL) {
    return refuse_missing_list(error);
  }
  enum provenance_status status = (file != NULL) ? provenance_internal_check_file(file) : PROVENANCE_BAD_ARGUMENT;
  if (status != PROVENANCE_OK) {
    return provenance_internal_report(error, (struct provenance_error){.status = status, .part = PROVENANCE_PART_GIVEN_FILE});
  }
  const struct provenance_file *known = find_path(files, file->path);
  if (known == NULL) {
    status = append_file(files, file);
  } else if (strcmp(known->sha256, file->sha256) != 0) {
    status = PROVENANCE_FILE_CHANGED;
  } else {
    // A run can read a file twice. The first time has said everything.
  }
  return provenance_internal_report(error, (struct provenance_error){.status = status});
}

/** {@inheritdoc} */
enum provenance_status provenance_files_add_text(struct provenance_files *files, const struct provenance_file *file, const char *text, struct provenance_error *error) {
  if (files == NULL) {
    return refuse_missing_list(error);
  }
  if (file == NULL || text == NULL) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_GIVEN_FILE});
  }
  char sha256[SHA256_HEX_SIZE];
  enum provenance_status status = provenance_internal_hash_text(text, sha256);
  if (status != PROVENANCE_OK) {
    return provenance_internal_report(error, (struct provenance_error){.status = status, .part = PROVENANCE_PART_GIVEN_FILE});
  }
  struct provenance_file hashed = *file;
  hashed.sha256 = sha256;
  return provenance_files_add(files, &hashed, error);
}

/**
 * Go back to the start of a file.
 *
 * @param FILE *stream
 *   The file.
 * @param struct provenance_error *error
 *   Receives the system's number. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK or PROVENANCE_READ_FAILED.
 */
static enum provenance_status go_to_start(FILE *stream, struct provenance_error *error) {
  if (fseek(stream, 0, SEEK_SET) != 0) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_READ_FAILED, .system_error = errno});
  }
  return PROVENANCE_OK;
}

/**
 * Hash a file from its start to its end.
 *
 * @param FILE *stream
 *   The file.
 * @param char *sha256_out
 *   Receives the SHA-256. It has SHA256_HEX_SIZE bytes.
 * @param struct provenance_error *error
 *   Receives the system's number. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK or PROVENANCE_READ_FAILED.
 */
static enum provenance_status hash_file(FILE *stream, char *sha256_out, struct provenance_error *error) {
  enum provenance_status status = go_to_start(stream, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  int system_error = 0;
  enum sha256_status hash_status = sha256_hash_stream_hex(stream, sha256_out, &system_error);
  if (hash_status != SHA256_OK) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_READ_FAILED, .system_error = system_error});
  }
  return PROVENANCE_OK;
}

/**
 * Let the caller read an open file from its start.
 *
 * @param FILE *stream
 *   The file.
 * @param const struct provenance_request *request
 *   What reads it.
 * @param struct provenance_error *error
 *   Receives the reason of a refusal. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_READ_FAILED or PROVENANCE_CALLBACK_FAILED.
 */
static enum provenance_status call_reader(FILE *stream, const struct provenance_request *request, struct provenance_error *error) {
  enum provenance_status status = go_to_start(stream, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  enum provenance_status reader_status = request->reader(stream, request->context);
  if (reader_status != PROVENANCE_OK) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_CALLBACK_FAILED});
  }

  // A reader that overlooks a failed read has used only a part of the file. errno can have another
  // number by now.
  if (ferror(stream) != 0) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_READ_FAILED});
  }
  return PROVENANCE_OK;
}

/**
 * Hash an open file, let the caller read it, and check that it still has the same hash.
 *
 * @param FILE *stream
 *   The file.
 * @param const struct provenance_request *request
 *   What reads it.
 * @param char *sha256_out
 *   Receives the SHA-256. It has SHA256_HEX_SIZE bytes.
 * @param struct provenance_error *error
 *   Receives the reason of a refusal. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_READ_FAILED, PROVENANCE_CALLBACK_FAILED or PROVENANCE_FILE_CHANGED.
 */
static enum provenance_status read_hashed(FILE *stream, const struct provenance_request *request, char *sha256_out, struct provenance_error *error) {
  enum provenance_status status = hash_file(stream, sha256_out, error);
  if (status != PROVENANCE_OK || request->reader == NULL) {
    return status;
  }
  status = call_reader(stream, request, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  char later_sha256[SHA256_HEX_SIZE];
  status = hash_file(stream, later_sha256, error);
  if (status == PROVENANCE_OK && strcmp(sha256_out, later_sha256) != 0) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_FILE_CHANGED});
  }
  return status;
}

/**
 * Open a file that can be read twice.
 *
 * @param const char *path
 *   The path.
 * @param FILE **stream_out
 *   Receives the file, on success only.
 * @param struct provenance_error *error
 *   Receives the reason of a refusal. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_KIND, PROVENANCE_MISSING or PROVENANCE_READ_FAILED.
 */
static enum provenance_status open_file(const char *path, FILE **stream_out, struct provenance_error *error) {
  enum provenance_status status = provenance_internal_check_kind(path, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  int system_error = 0;
  enum file_status file_status = file_open(path, stream_out, &system_error);
  return provenance_internal_report_file(error, file_status, system_error);
}

/**
 * Open a file, hash it, let the caller read it, and close it.
 *
 * @param const struct provenance_request *request
 *   The file, and what reads it.
 * @param char *sha256_out
 *   Receives the SHA-256. It has SHA256_HEX_SIZE bytes.
 * @param struct provenance_error *error
 *   Receives the reason of a refusal. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, or why it can't be read, as provenance_files_read() gives it.
 */
static enum provenance_status read_file(const struct provenance_request *request, char *sha256_out, struct provenance_error *error) {
  FILE *stream = NULL;
  enum provenance_status status = open_file(request->path, &stream, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  status = read_hashed(stream, request, sha256_out, error);
  int system_error = 0;
  enum file_status close_status = file_close(stream, &system_error);

  // The first reason counts.
  return (status == PROVENANCE_OK) ? provenance_internal_report_file(error, close_status, system_error) : status;
}

/** {@inheritdoc} */
enum provenance_status provenance_files_read(struct provenance_files *files, const struct provenance_request *request, struct provenance_error *error) {
  if (files == NULL) {
    return refuse_missing_list(error);
  }
  enum provenance_status status = (request != NULL) ? provenance_internal_check_place(request->path, request->role) : PROVENANCE_BAD_ARGUMENT;
  if (status != PROVENANCE_OK) {
    return provenance_internal_report(error, (struct provenance_error){.status = status, .part = PROVENANCE_PART_GIVEN_FILE});
  }
  char sha256[SHA256_HEX_SIZE];
  status = read_file(request, sha256, error);
  const struct provenance_file file = {.path = request->path, .role = request->role, .sha256 = sha256};
  return (status == PROVENANCE_OK) ? provenance_files_add(files, &file, error) : status;
}
