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
 * @file check.c
 * @brief Check a whole record, and calculate the SHA-256 of its settings on the way.
 */

#include <stddef.h>
#include <string.h>
#include "check.h"
#include "error.h"
#include "form.h"

/** {@inheritdoc} */
enum provenance_status provenance_internal_hash_text(const char *text, char *sha256_out) {
  size_t length = strlen(text);
  enum sha256_status status = sha256_hash_hex(text, length, sha256_out);
  return (status == SHA256_OK) ? PROVENANCE_OK : PROVENANCE_TOO_LARGE;
}

/**
 * Check the command line.
 *
 * @param const struct provenance_record *record
 *   The record.
 *
 * @return struct provenance_error
 *   What is wrong, or PROVENANCE_OK.
 */
static struct provenance_error check_command(const struct provenance_record *record) {
  if (record->arguments == NULL && record->argument_count > 0) {
    return (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_COMMAND};
  }
  for (size_t i = 0; i < record->argument_count; i++) {
    enum provenance_status status = provenance_internal_check_text(record->arguments[i]);
    if (status != PROVENANCE_OK) {
      return (struct provenance_error){.status = status, .part = PROVENANCE_PART_COMMAND, .place = i};
    }
  }
  return (struct provenance_error){.status = PROVENANCE_OK};
}

/**
 * Check what the program was built from.
 *
 * @param const struct provenance_record *record
 *   The record.
 *
 * @return struct provenance_error
 *   What is wrong, or PROVENANCE_OK.
 */
static struct provenance_error check_build(const struct provenance_record *record) {
  enum provenance_status status = provenance_internal_check_text(record->commit);
  if (status != PROVENANCE_OK) {
    return (struct provenance_error){.status = status, .part = PROVENANCE_PART_COMMIT};
  }
  status = provenance_internal_check_sha256(record->code_version);
  if (status != PROVENANCE_OK) {
    return (struct provenance_error){.status = status, .part = PROVENANCE_PART_CODE_VERSION};
  }
  return (struct provenance_error){.status = PROVENANCE_OK};
}

/**
 * Check the settings, and calculate their SHA-256.
 *
 * @param const struct provenance_record *record
 *   The record.
 * @param char *sha256_out
 *   Receives the SHA-256, or the empty text without settings.
 *
 * @return struct provenance_error
 *   What is wrong, or PROVENANCE_OK.
 */
static struct provenance_error check_settings(const struct provenance_record *record, char *sha256_out) {
  sha256_out[0] = '\0';
  if (record->settings == NULL && record->settings_sha256 != NULL) {
    return (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_SETTINGS};
  }
  if (record->settings == NULL) {
    return (struct provenance_error){.status = PROVENANCE_OK};
  }
  enum provenance_status status = provenance_internal_hash_text(record->settings, sha256_out);
  if (status != PROVENANCE_OK) {
    return (struct provenance_error){.status = status, .part = PROVENANCE_PART_SETTINGS};
  }
  if (record->settings_sha256 != NULL && strcmp(record->settings_sha256, sha256_out) != 0) {
    return (struct provenance_error){.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_SETTINGS_SHA256};
  }
  return (struct provenance_error){.status = PROVENANCE_OK};
}

/**
 * Check the lines of the program's own.
 *
 * @param const struct provenance_record *record
 *   The record.
 *
 * @return struct provenance_error
 *   What is wrong, or PROVENANCE_OK.
 */
static struct provenance_error check_lines(const struct provenance_record *record) {
  if (record->lines == NULL && record->line_count > 0) {
    return (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_LINE};
  }
  for (size_t i = 0; i < record->line_count; i++) {
    enum provenance_status status = provenance_internal_check_line(&record->lines[i]);
    if (status != PROVENANCE_OK) {
      return (struct provenance_error){.status = status, .part = PROVENANCE_PART_LINE, .place = i};
    }
  }
  return (struct provenance_error){.status = PROVENANCE_OK};
}

/**
 * Check the files.
 *
 * @param const struct provenance_record *record
 *   The record.
 *
 * @return struct provenance_error
 *   What is wrong, or PROVENANCE_OK.
 */
static struct provenance_error check_files(const struct provenance_record *record) {
  if (record->files == NULL && record->file_count > 0) {
    return (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_FILE};
  }
  for (size_t i = 0; i < record->file_count; i++) {
    enum provenance_status status = provenance_internal_check_file(&record->files[i]);
    if (status != PROVENANCE_OK) {
      return (struct provenance_error){.status = status, .part = PROVENANCE_PART_FILE, .place = i};
    }
  }
  return (struct provenance_error){.status = PROVENANCE_OK};
}

/** {@inheritdoc} */
enum provenance_status provenance_internal_check_record(const struct provenance_record *record, char *settings_sha256_out, struct provenance_error *error) {
  if (record == NULL) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT});
  }
  struct provenance_error found = check_command(record);
  if (found.status == PROVENANCE_OK) {
    found = check_build(record);
  }
  if (found.status == PROVENANCE_OK) {
    found = check_settings(record, settings_sha256_out);
  }
  if (found.status == PROVENANCE_OK) {
    found = check_lines(record);
  }
  if (found.status == PROVENANCE_OK) {
    found = check_files(record);
  }
  return provenance_internal_report(error, found);
}

/** {@inheritdoc} */
enum provenance_status provenance_check_record(const struct provenance_record *record, struct provenance_error *error) {
  char settings_sha256[SHA256_HEX_SIZE];
  return provenance_internal_check_record(record, settings_sha256, error);
}
