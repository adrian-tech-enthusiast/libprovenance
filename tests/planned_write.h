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
 * @file planned_write.h
 * @brief Let file_write_safely() of libfile answer what a test wants.
 *
 * Some of its answers come from a drive that no test machine has. The test program is linked with
 * --wrap=file_write_safely, so each call goes through __wrap_file_write_safely() first.
 */

#ifndef PLANNED_WRITE_H
#define PLANNED_WRITE_H

#include <file_options.h>
#include <file_status_codes.h>

/**
 * Plan the answer of the next call, which writes its file all the same. The ones behind it work as
 * always.
 *
 * @param enum file_status status
 *   The status that it gives.
 * @param int system_error
 *   The number of the system that it gives.
 */
void plan_write(enum file_status status, int system_error);

/**
 * Give what the last call was told about the disk.
 *
 * @return enum file_sync
 *   Its third argument.
 */
enum file_sync last_write_sync(void);

#endif // PLANNED_WRITE_H
