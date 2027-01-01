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
 * @file planned_write.c
 * @brief Let file_write_safely() of libfile answer what a test wants.
 */

#include <file_draft.h>
#include <file_options.h>
#include <file_status_codes.h>
#include "planned_write.h"

/**
 * The status that the next call gives. FILE_OK for a call that works as always.
 */
static enum file_status planned_status = FILE_OK;

/**
 * The number of the system that the next call gives.
 */
static int planned_error;

/**
 * What the last call was told about the disk.
 */
static enum file_sync used_sync = FILE_NOT_SYNCED;

/** {@inheritdoc} */
void plan_write(enum file_status status, int system_error) {
  planned_status = status;
  planned_error = system_error;
}

/** {@inheritdoc} */
enum file_sync last_write_sync(void) {
  return used_sync;
}

/**
 * Call the real file_write_safely().
 *
 * @param const char *path
 *   The path of the file.
 * @param file_writer_function writer
 *   What writes the contents.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param void *context
 *   What the writer gets.
 * @param int *system_error_out
 *   Receives the number of the system. It may be NULL.
 *
 * @return enum file_status
 *   What it gives.
 */
enum file_status __real_file_write_safely(const char *path, file_writer_function writer, enum file_sync sync, void *context, int *system_error_out);

/**
 * Write a file, and answer as planned.
 *
 * @param const char *path
 *   The path of the file.
 * @param file_writer_function writer
 *   What writes the contents.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param void *context
 *   What the writer gets.
 * @param int *system_error_out
 *   Receives the number of the system. It may be NULL.
 *
 * @return enum file_status
 *   The planned status, or what the real one gives.
 */
enum file_status __wrap_file_write_safely(const char *path, file_writer_function writer, enum file_sync sync, void *context, int *system_error_out);

/** {@inheritdoc} */
enum file_status __wrap_file_write_safely(const char *path, file_writer_function writer, enum file_sync sync, void *context, int *system_error_out) {
  used_sync = sync;
  enum file_status status = __real_file_write_safely(path, writer, sync, context, system_error_out);
  if (planned_status == FILE_OK || status != FILE_OK) {
    return status;
  }
  status = planned_status;
  *system_error_out = planned_error;
  planned_status = FILE_OK;
  return status;
}
