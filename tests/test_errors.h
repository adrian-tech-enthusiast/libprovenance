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
 * @file test_errors.h
 * @brief Look at every field of an error.
 */

#ifndef TEST_ERRORS_H
#define TEST_ERRORS_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/provenance_status_codes.h"

/**
 * Make an error in which no field has a value that a call gives. So a field that a call forgets is
 * found.
 *
 * @return struct provenance_error
 *   The error.
 */
struct provenance_error test_errors_spoil(void);

/**
 * Compare every field of an error, and the status that the call gave.
 *
 * @param enum provenance_status status
 *   What the call gave.
 * @param const struct provenance_error *error
 *   The error that it filled.
 * @param const struct provenance_error *expected
 *   What it should be.
 *
 * @return bool
 *   True when both say the same.
 */
bool test_errors_are_as(enum provenance_status status, const struct provenance_error *error, const struct provenance_error *expected);

/**
 * Report whether a call has said what it should.
 *
 * @param const char *subject
 *   The function that was called.
 * @param const char *name
 *   Which check it is.
 * @param enum provenance_status status
 *   What the call gave.
 * @param const struct provenance_error *error
 *   The error that it filled.
 * @param const struct provenance_error *expected
 *   What it should be.
 *
 * @return size_t
 *   0 when both say the same; otherwise 1.
 */
size_t test_errors_report(const char *subject, const char *name, enum provenance_status status, const struct provenance_error *error, const struct provenance_error *expected);

#endif // TEST_ERRORS_H
