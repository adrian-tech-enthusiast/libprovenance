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
 * @file error.c
 * @brief Fill the error of a caller, say what an answer of libfile means here, and refuse a path
 *   that leads to no file.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <file_place.h>
#include "error.h"

/**
 * An answer of libfile, and the one of this library that says the same.
 */
struct file_answer {

  /**
   * The answer of libfile.
   *
   * @var enum file_status file_status.
   */
  enum file_status file_status;

  /**
   * The one of this library.
   *
   * @var enum provenance_status status.
   */
  enum provenance_status status;

  /**
   * Whether the number that came with it is the system's.
   *
   * @var bool has_number.
   */
  bool has_number;
};

/**
 * All answers that a caller can do something else with. The others are a write that failed.
 */
static const struct file_answer file_answers[] = {
  {FILE_OK, PROVENANCE_OK, false},
  {FILE_BAD_ARGUMENT, PROVENANCE_BAD_ARGUMENT, false},
  {FILE_NO_MEMORY, PROVENANCE_NO_MEMORY, false},
  {FILE_TOO_LARGE, PROVENANCE_TOO_LARGE, false},
  {FILE_WRONG_FORM, PROVENANCE_WRONG_FORM, false},
  {FILE_READ_FAILED, PROVENANCE_READ_FAILED, true},
  {FILE_MISSING, PROVENANCE_MISSING, true},
  {FILE_WRONG_KIND, PROVENANCE_WRONG_KIND, true},
  {FILE_IN_USE, PROVENANCE_IN_USE, false},
  {FILE_NAME_NOT_SYNCED, PROVENANCE_NAME_NOT_SYNCED, true},
};

/** {@inheritdoc} */
enum provenance_status provenance_internal_report(struct provenance_error *error, struct provenance_error report) {
  if (error != NULL) {
    *error = report;
  }
  return report.status;
}

/** {@inheritdoc} */
enum provenance_status provenance_internal_report_file(struct provenance_error *error, enum file_status file_status, int system_error) {
  struct provenance_error report = {.status = PROVENANCE_WRITE_FAILED, .system_error = system_error};
  for (size_t i = 0; i < sizeof(file_answers) / sizeof(file_answers[0]); i++) {
    if (file_answers[i].file_status == file_status) {
      report.status = file_answers[i].status;
      report.system_error = file_answers[i].has_number ? system_error : 0;
    }
  }
  return provenance_internal_report(error, report);
}

/** {@inheritdoc} */
enum provenance_status provenance_internal_check_kind(const char *path, struct provenance_error *error) {
  enum file_kind kind = file_find_kind(path, NULL);
  if (kind != FILE_KIND_FOLDER && kind != FILE_KIND_OTHER) {
    return PROVENANCE_OK;
  }
  int system_error = (kind == FILE_KIND_FOLDER) ? EISDIR : EINVAL;
  return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_WRONG_KIND, .system_error = system_error});
}
