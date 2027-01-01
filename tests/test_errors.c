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
 * @file test_errors.c
 * @brief Look at every field of an error.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "test_errors.h"

/** {@inheritdoc} */
struct provenance_error test_errors_spoil(void) {
  return (struct provenance_error){.status = PROVENANCE_NAME_NOT_SYNCED, .part = PROVENANCE_PART_SETTINGS, .place = SIZE_MAX, .line = SIZE_MAX, .system_error = -1};
}

/** {@inheritdoc} */
bool test_errors_are_as(enum provenance_status status, const struct provenance_error *error, const struct provenance_error *expected) {
  bool is_same_status = (status == expected->status && error->status == expected->status);
  bool is_same_place = (error->part == expected->part && error->place == expected->place && error->line == expected->line);
  return is_same_status && is_same_place && error->system_error == expected->system_error;
}

/** {@inheritdoc} */
size_t test_errors_report(const char *subject, const char *name, enum provenance_status status, const struct provenance_error *error, const struct provenance_error *expected) {
  bool is_as_expected = test_errors_are_as(status, error, expected);
  return unit_test_report(subject, name, is_as_expected);
}
