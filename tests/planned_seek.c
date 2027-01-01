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
 * @file planned_seek.c
 * @brief Let fseek() fail when a test wants it.
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include "planned_seek.h"

/**
 * How many calls are left until the one that fails, with it. 0 when none fails.
 */
static size_t calls_left;

/**
 * What errno is then.
 */
static int planned_error;

/** {@inheritdoc} */
void plan_failed_seek(size_t call_number, int system_error) {
  calls_left = call_number;
  planned_error = system_error;
}

/**
 * Call the real fseek().
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   Where to go.
 * @param int origin
 *   From where the offset counts.
 *
 * @return int
 *   What it gives.
 */
int __real_fseek(FILE *stream, long offset, int origin);

/**
 * Go to a place of a stream, or fail as planned.
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   Where to go.
 * @param int origin
 *   From where the offset counts.
 *
 * @return int
 *   What the real one gives, or -1.
 */
int __wrap_fseek(FILE *stream, long offset, int origin);

/** {@inheritdoc} */
int __wrap_fseek(FILE *stream, long offset, int origin) {
  if (calls_left > 0) {
    calls_left--;
    if (calls_left == 0) {
      errno = planned_error;
      return -1;
    }
  }
  return __real_fseek(stream, offset, origin);
}
