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
 * @file status_unit_tests.c
 * @brief The tests of the sentences and of the words for the parts.
 */

#include <stddef.h>
#include <string.h>
#include <test.h>
#include "../include/provenance_status_codes.h"
#include "status_unit_tests.h"

/**
 * The first numbers that are no status and no part.
 */
#define STATUS_COUNT 13
#define PART_COUNT 8

/**
 * The words for the parts, in their order.
 */
static const char *const part_names[PART_COUNT] = {"", "command", "commit", "code_version", "config_sha256", "line", "input", "config"};

/**
 * Check that each status has a sentence of its own.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_sentences(void) {
  const char *unknown_sentence = provenance_status_text((enum provenance_status)STATUS_COUNT);
  size_t failure_count = unit_test_text("provenance_status_text(): a number that is no status", unknown_sentence, "This number is no status of libprovenance.");
  size_t wrong_count = 0;
  for (size_t i = 0; i < STATUS_COUNT; i++) {
    const char *sentence = provenance_status_text((enum provenance_status)i);
    size_t length = strlen(sentence);
    wrong_count += (length < 2 || sentence[length - 1] != '.');
    wrong_count += (strcmp(sentence, unknown_sentence) == 0);
    for (size_t j = 0; j < i; j++) {
      const char *earlier_sentence = provenance_status_text((enum provenance_status)j);
      wrong_count += (strcmp(sentence, earlier_sentence) == 0);
    }
  }
  failure_count += unit_test_report("provenance_status_text()", "each status has a sentence of its own", wrong_count == 0);
  const char *missing_sentence = provenance_status_text(PROVENANCE_MISSING);
  return failure_count + unit_test_text("provenance_status_text(): a missing file", missing_sentence, "There is no such file or folder.");
}

/** {@inheritdoc} */
size_t run_status_unit_tests(void) {
  size_t failure_count = test_sentences();
  for (size_t i = 0; i < PART_COUNT; i++) {
    unit_test_begin_numbered_case("provenance_part_name(): part", i);
    const char *name = provenance_part_name((enum provenance_part)i);
    failure_count += unit_test_text("its word", name, part_names[i]);
  }
  unit_test_end_case();
  const char *unknown_name = provenance_part_name((enum provenance_part)PART_COUNT);
  return failure_count + unit_test_text("provenance_part_name(): a number that is no part", unknown_name, "");
}
