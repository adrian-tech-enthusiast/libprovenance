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
 * @file planned_close.h
 * @brief Let file_close() of libfile fail when a test wants it. A file that was only read never
 *   does it.
 *
 * The test program is linked with --wrap=file_close, so each call goes through __wrap_file_close()
 * first.
 */

#ifndef PLANNED_CLOSE_H
#define PLANNED_CLOSE_H

/**
 * Plan that the next call fails. The file is closed all the same.
 *
 * @param int system_error
 *   The number of the system that it gives.
 */
void plan_failed_close(int system_error);

#endif // PLANNED_CLOSE_H
