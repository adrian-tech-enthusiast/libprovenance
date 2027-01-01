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
 * @file planned_seek.h
 * @brief Let fseek() fail when a test wants it. An ordinary file never does it.
 *
 * The test program is linked with --wrap=fseek, so each call goes through __wrap_fseek() first.
 */

#ifndef PLANNED_SEEK_H
#define PLANNED_SEEK_H

#include <stddef.h>

/**
 * Plan that one call fails. The others work as always.
 *
 * @param size_t call_number
 *   Which one it is, counted from 1 for the next call.
 * @param int system_error
 *   What errno is then.
 */
void plan_failed_seek(size_t call_number, int system_error);

#endif // PLANNED_SEEK_H
