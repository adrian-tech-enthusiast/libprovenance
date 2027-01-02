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
 * @file write.c
 * @brief Write a record: one line for each fact, and the text of the settings at the end.
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <file_draft.h>
#include <file_stream.h>
#include <sha256.h>
#include "../include/provenance_record.h"
#include "check.h"
#include "error.h"
#include "form.h"

/**
 * A record that was checked, with the SHA-256 of its settings.
 */
struct checked_record {

  /**
   * The record.
   *
   * @var const struct provenance_record *record.
   */
  const struct provenance_record *record;

  /**
   * The SHA-256 of its settings.
   *
   * @var char settings_sha256[SHA256_HEX_SIZE].
   */
  char settings_sha256[SHA256_HEX_SIZE];
};

/**
 * Write a text. Whoever closes the stream finds a write that failed.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const char *text
 *   The text.
 */
static void write_text(FILE *stream, const char *text) {
  (void)fputs(text, stream); // The stream keeps the failure.
}

/**
 * Write a line with a name and a value.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const char *name
 *   The name.
 * @param const char *value
 *   The value.
 */
static void write_line(FILE *stream, const char *name, const char *value) {
  write_text(stream, name);
  write_text(stream, VALUE_SEPARATOR);
  write_text(stream, value);
  write_text(stream, "\n");
}

/**
 * Write the command line, with one space in front of each argument.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct provenance_record *record
 *   The record.
 */
static void write_command(FILE *stream, const struct provenance_record *record) {
  write_text(stream, NAME_COMMAND ":");
  for (size_t i = 0; i < record->argument_count; i++) {
    write_text(stream, " ");
    write_text(stream, record->arguments[i]);
  }
  write_text(stream, "\n");
}

/**
 * Write the line of a file.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct provenance_file *file
 *   The file.
 */
static void write_file(FILE *stream, const struct provenance_file *file) {
  write_text(stream, NAME_FILE VALUE_SEPARATOR);
  write_text(stream, file->path);
  write_text(stream, ROLE_START);
  write_text(stream, file->role);
  write_text(stream, ROLE_END);
  write_text(stream, file->sha256);
  if (file->note != NULL && file->note[0] != '\0') {
    write_text(stream, " ");
    write_text(stream, file->note);
  }
  write_text(stream, "\n");
}

/**
 * Write a whole record.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct checked_record *checked
 *   The record.
 */
static void write_record(FILE *stream, const struct checked_record *checked) {
  const struct provenance_record *record = checked->record;
  write_command(stream, record);
  write_line(stream, NAME_COMMIT, record->commit);
  write_line(stream, NAME_CODE_VERSION, record->code_version);
  if (record->settings != NULL) {
    write_line(stream, NAME_SETTINGS_SHA256, checked->settings_sha256);
  }
  for (size_t i = 0; i < record->line_count; i++) {
    write_line(stream, record->lines[i].name, record->lines[i].value);
  }
  for (size_t i = 0; i < record->file_count; i++) {
    write_file(stream, &record->files[i]);
  }

  // The settings come last and unchanged: whatever follows this line is their text.
  if (record->settings != NULL) {
    write_text(stream, NAME_SETTINGS ":\n");
    write_text(stream, record->settings);
  }
}

/**
 * Write a record into a draft: a file_writer_function.
 *
 * @param FILE *stream
 *   The stream of the draft.
 * @param void *context
 *   The struct checked_record.
 *
 * @return enum file_status
 *   FILE_OK always: the draft looks at the writes.
 */
static enum file_status write_to_draft(FILE *stream, void *context) {
  const struct checked_record *checked = context;
  write_record(stream, checked);
  return FILE_OK;
}

/** {@inheritdoc} */
enum provenance_status provenance_write(const struct provenance_record *record, const char *path, enum file_sync sync, struct provenance_error *error) {
  struct checked_record checked = {.record = record};
  enum provenance_status status = provenance_internal_check_record(record, checked.settings_sha256, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  int system_error = 0;
  enum file_status file_status = file_write_safely(path, write_to_draft, sync, &checked, &system_error);
  return provenance_internal_report_file(error, file_status, system_error);
}

/** {@inheritdoc} */
enum provenance_status provenance_write_text(const struct provenance_record *record, FILE *stream, struct provenance_error *error) {
  struct checked_record checked = {.record = record};
  enum provenance_status status = provenance_internal_check_record(record, checked.settings_sha256, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  if (stream == NULL || file_is_wide_stream(stream)) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT});
  }

  // After a write that failed, the stream can end with a part of a line.
  if (ferror(stream) != 0) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_WRITE_FAILED});
  }
  write_record(stream, &checked);
  if (ferror(stream) != 0) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_WRITE_FAILED, .system_error = errno});
  }
  return PROVENANCE_OK;
}
