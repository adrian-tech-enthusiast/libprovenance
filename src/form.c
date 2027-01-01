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
 * @file form.c
 * @brief What each text of a record may hold, for a record that is written and for one that is
 * read.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <sha256.h>
#include <str_question.h>
#include "form.h"

/** {@inheritdoc} */
enum provenance_status provenance_internal_check_text(const char *text) {
  if (text == NULL) {
    return PROVENANCE_BAD_ARGUMENT;
  }
  return (strpbrk(text, "\r\n") == NULL) ? PROVENANCE_OK : PROVENANCE_WRONG_FORM;
}

/** {@inheritdoc} */
enum provenance_status provenance_internal_check_sha256(const char *text) {
  if (text == NULL) {
    return PROVENANCE_BAD_ARGUMENT;
  }
  char digits[SHA256_HEX_SIZE];
  enum sha256_status status = sha256_read_whole_hex(text, digits);
  return (status == SHA256_OK) ? PROVENANCE_OK : PROVENANCE_WRONG_FORM;
}

/** {@inheritdoc} */
enum provenance_status provenance_internal_check_line(const struct provenance_line *line) {
  static const char *const library_names[] = {NAME_COMMAND, NAME_COMMIT, NAME_CODE_VERSION, NAME_SETTINGS_SHA256, NAME_SETTINGS, NAME_FILE};
  enum provenance_status status = provenance_internal_check_text(line->name);
  if (status != PROVENANCE_OK) {
    return status;
  }
  bool is_taken = str_has_text(line->name, library_names, NULL, sizeof(library_names) / sizeof(library_names[0]));
  if (is_taken || line->name[0] == '\0' || strchr(line->name, ':') != NULL) {
    return PROVENANCE_WRONG_FORM;
  }
  return provenance_internal_check_text(line->value);
}

/** {@inheritdoc} */
enum provenance_status provenance_internal_check_place(const char *path, const char *role) {
  enum provenance_status status = provenance_internal_check_text(path);
  if (status == PROVENANCE_OK) {
    status = provenance_internal_check_text(role);
  }
  if (status != PROVENANCE_OK) {
    return status;
  }

  // The last bracket of a line begins the role, and the next one behind it ends it.
  bool is_right = path[0] != '\0' && role[0] != '\0' && strpbrk(role, "()") == NULL;
  return is_right ? PROVENANCE_OK : PROVENANCE_WRONG_FORM;
}

/**
 * Check what the program says behind a SHA-256.
 *
 * @param const char *note
 *   The note, or NULL for none.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, or PROVENANCE_WRONG_FORM.
 */
static enum provenance_status check_note(const char *note) {
  if (note == NULL) {
    return PROVENANCE_OK;
  }

  // A space stands in front of it, so a bracket at its beginning looks like the one of the role.
  if (note[0] == '(' || strstr(note, ROLE_START) != NULL) {
    return PROVENANCE_WRONG_FORM;
  }
  return provenance_internal_check_text(note);
}

/** {@inheritdoc} */
enum provenance_status provenance_internal_check_file(const struct provenance_file *file) {
  enum provenance_status status = provenance_internal_check_place(file->path, file->role);
  if (status == PROVENANCE_OK) {
    status = provenance_internal_check_sha256(file->sha256);
  }
  return (status == PROVENANCE_OK) ? check_note(file->note) : status;
}
