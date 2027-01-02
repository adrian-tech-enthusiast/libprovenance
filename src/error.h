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
 * @file error.h
 * @brief Fill the error of a caller, say what an answer of libfile means here, and refuse a path
 *   that leads to no file.
 */

#ifndef ERROR_H
#define ERROR_H

#include <file_status_codes.h>
#include "../include/provenance_status_codes.h"

/**
 * Give a caller its error.
 *
 * @param struct provenance_error *error
 *   Receives the report. It may be NULL.
 * @param struct provenance_error report
 *   What there is to say. With the status PROVENANCE_OK, every other field is 0.
 *
 * @return enum provenance_status
 *   The status of the report.
 */
enum provenance_status provenance_internal_report(struct provenance_error *error, struct provenance_error report);

/**
 * Give a caller its error, when libfile has answered.
 *
 * @param struct provenance_error *error
 *   Receives the report. It may be NULL.
 * @param enum file_status file_status
 *   The answer.
 * @param int system_error
 *   The number that came with it.
 *
 * @return enum provenance_status
 *   The status that says the same, and PROVENANCE_OK for FILE_OK.
 */
enum provenance_status provenance_internal_report_file(struct provenance_error *error, enum file_status file_status, int system_error);

/**
 * Check that a path doesn't lead to a folder, a pipe or a device. It asks before the path is
 * opened, because a pipe without a writer would never open.
 *
 * @param const char *path
 *   The path. NULL leads to nothing.
 * @param struct provenance_error *error
 *   Receives the reason of a refusal. It may be NULL, and it stays as it is without a refusal.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, also for a path that leads to nothing, or PROVENANCE_WRONG_KIND.
 */
enum provenance_status provenance_internal_check_kind(const char *path, struct provenance_error *error);

#endif // ERROR_H
