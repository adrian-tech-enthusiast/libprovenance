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
 * @file planned_close.c
 * @brief Let file_close() of libfile fail when a test wants it.
 */

#include <stdio.h>
#include <file_status_codes.h>
#include <file_stream.h>
#include "planned_close.h"

/**
 * The number of the system that the next call gives. 0 for a call that works as always.
 */
static int planned_error;

/** {@inheritdoc} */
void plan_failed_close(int system_error) {
  planned_error = system_error;
}

/**
 * Call the real file_close().
 *
 * @param FILE *stream
 *   The stream.
 * @param int *system_error_out
 *   Receives the number of the system. It may be NULL.
 *
 * @return enum file_status
 *   What it gives.
 */
enum file_status __real_file_close(FILE *stream, int *system_error_out);

/**
 * Close a file, and fail as planned.
 *
 * @param FILE *stream
 *   The stream.
 * @param int *system_error_out
 *   Receives the number of the system. It may be NULL.
 *
 * @return enum file_status
 *   What the real one gives, or FILE_READ_FAILED.
 */
enum file_status __wrap_file_close(FILE *stream, int *system_error_out);

/** {@inheritdoc} */
enum file_status __wrap_file_close(FILE *stream, int *system_error_out) {
  enum file_status status = __real_file_close(stream, system_error_out);
  if (planned_error == 0) {
    return status;
  }
  if (system_error_out != NULL) {
    *system_error_out = planned_error;
  }
  planned_error = 0;
  return FILE_READ_FAILED;
}
