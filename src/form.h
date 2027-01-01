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
 * @file form.h
 * @brief The names of the lines of a record, and what each text may hold.
 */

#ifndef FORM_H
#define FORM_H

#include "../include/provenance_record.h"
#include "../include/provenance_status_codes.h"

/**
 * The lines that every record has.
 */
#define NAME_COMMAND "command"
#define NAME_COMMIT "commit"
#define NAME_CODE_VERSION "code_version"

/**
 * The two lines of a record with settings. Behind the second one, the text of the settings begins
 * on a line of its own.
 */
#define NAME_SETTINGS_SHA256 "config_sha256"
#define NAME_SETTINGS "config"

/**
 * The line of a file, and what stands around its role: "path (role) sha256 digits note".
 */
#define NAME_FILE "input"
#define ROLE_START " ("
#define ROLE_END ") sha256 "

/**
 * What stands between a name and its value.
 */
#define VALUE_SEPARATOR ": "

/**
 * Check a text that stands on one line.
 *
 * @param const char *text
 *   The text. It may be empty.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM for one with a line break, or PROVENANCE_BAD_ARGUMENT for
 *   NULL.
 */
enum provenance_status provenance_internal_check_text(const char *text);

/**
 * Check a text that has to be a SHA-256.
 *
 * @param const char *text
 *   The text.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK for 64 hexadecimal digits in lowercase and nothing else, PROVENANCE_WRONG_FORM,
 *   or PROVENANCE_BAD_ARGUMENT for NULL.
 */
enum provenance_status provenance_internal_check_sha256(const char *text);

/**
 * Check a line of the program's own.
 *
 * @param const struct provenance_line *line
 *   The line.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM, or PROVENANCE_BAD_ARGUMENT for a text that is NULL.
 */
enum provenance_status provenance_internal_check_line(const struct provenance_line *line);

/**
 * Check the path and the role of a file, before somebody knows its SHA-256.
 *
 * @param const char *path
 *   The path.
 * @param const char *role
 *   The role.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM, or PROVENANCE_BAD_ARGUMENT for a text that is NULL.
 */
enum provenance_status provenance_internal_check_place(const char *path, const char *role);

/**
 * Check a file with all of its texts.
 *
 * @param const struct provenance_file *file
 *   The file.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM, or PROVENANCE_BAD_ARGUMENT for a path, a role or a
 *   SHA-256 that is NULL.
 */
enum provenance_status provenance_internal_check_file(const struct provenance_file *file);

#endif // FORM_H
