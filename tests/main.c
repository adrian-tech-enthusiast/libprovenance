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
 * @file main.c
 * @brief Run every group of tests, each one in a folder of its own.
 */

#include <stddef.h>
#include <allocator_counter_groups.h>
#include <test.h>
#include "build_unit_tests.h"
#include "check_unit_tests.h"
#include "damage_unit_tests.h"
#include "error_text_unit_tests.h"
#include "files_unit_tests.h"
#include "memory_unit_tests.h"
#include "random_unit_tests.h"
#include "read_file_unit_tests.h"
#include "read_unit_tests.h"
#include "status_unit_tests.h"
#include "write_unit_tests.h"

/**
 * The groups, in the order in which they run. None may leave a block of memory, an open file or a
 * file in the folder.
 */
static const struct unit_test_group groups[] = {
  {"records that can't be written", run_check_unit_tests, "build"},
  {"writing a record", run_write_unit_tests, "build"},
  {"reading a record", run_read_unit_tests, "build"},
  {"damaged copies of a record", run_damage_unit_tests, "build"},
  {"random records", run_random_unit_tests, "build"},
  {"the list of files", run_files_unit_tests, NULL},
  {"a file that is hashed while it is read", run_read_file_unit_tests, "build"},
  {"what a program was built from", run_build_unit_tests, NULL},
  {"the sentences", run_status_unit_tests, NULL},
  {"the sentence of an error", run_error_text_unit_tests, NULL},
  {"missing memory", run_memory_unit_tests, "build"},
};

/**
 * Run the tests.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed; otherwise EXIT_FAILURE.
 */
int main(void) {
  return allocator_counter_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
