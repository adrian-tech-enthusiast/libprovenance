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
 * @file damage_unit_tests.c
 * @brief The tests of damaged copies of a record.
 *
 * A copy is refused, or the reading says exactly what the damaged file says: written again, it
 * gives the same bytes. And no damage inside the settings is taken. One cut can't be seen: a file
 * that ends behind its third line is a whole record without settings.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <file_options.h>
#include <test.h>
#include <test_files.h>
#include "../include/provenance_record.h"
#include "damage_unit_tests.h"
#include "test_records.h"

/**
 * The file of the record, and the room for a copy with one byte more.
 */
#define TEXT_LENGTH (sizeof(WHOLE_TEXT) - 1)
#define COPY_SIZE (TEXT_LENGTH + 1)

/**
 * The bytes that are put into a copy. The zero byte is among them.
 */
static const char damaging_bytes[] = {'\0', '\n', '\r', ' ', ':', '(', ')', '0', 'f', 'z', '\x01', '\xFF'};

/**
 * What the copies have given.
 */
struct damage_result {

  /**
   * The copies that were refused.
   *
   * @var size_t refused_count.
   */
  size_t refused_count;

  /**
   * The copies that were read, and say what their bytes say.
   *
   * @var size_t read_count.
   */
  size_t read_count;

  /**
   * Those of them that have no settings.
   *
   * @var size_t without_settings_count.
   */
  size_t without_settings_count;

  /**
   * The copies that were read as something else, or whose settings have changed.
   *
   * @var size_t wrong_count.
   */
  size_t wrong_count;
};

/**
 * Read a copy, and add what it gives.
 *
 * @param const char *copy
 *   The bytes of the copy.
 * @param size_t length
 *   How many there are.
 * @param struct damage_result *result
 *   The result.
 */
static void read_copy(const char *copy, size_t length, struct damage_result *result) {
  result->wrong_count += unit_test_write_bytes(TEST_PATH, copy, length);
  struct provenance_reading *reading = NULL;
  struct provenance_error error;
  enum provenance_status status = provenance_read(TEST_PATH, PROVENANCE_NO_LIMIT, &reading, &error);
  if (status != PROVENANCE_OK) {
    result->refused_count++;
    result->wrong_count += (status != PROVENANCE_WRONG_FORM || reading != NULL);
    return;
  }
  result->read_count++;
  const struct provenance_record *record = provenance_reading_record(reading);
  if (record->settings == NULL) {
    result->without_settings_count++;
  } else {
    result->wrong_count += (strcmp(record->settings, SETTINGS) != 0);
  }
  status = provenance_write(record, "again.txt", FILE_NOT_SYNCED, NULL);
  result->wrong_count += (status != PROVENANCE_OK || !unit_test_has_file_bytes("again.txt", copy, length));
  provenance_reading_destroy(&reading);
}

/**
 * Damage one place of the text in every way: leave its byte out, put another one in its place, and
 * put one in front of it.
 *
 * @param size_t place
 *   The place.
 * @param struct damage_result *result
 *   The result.
 */
static void damage_place(size_t place, struct damage_result *result) {
  char copy[COPY_SIZE];
  size_t rest = TEXT_LENGTH - place - 1;
  memcpy(copy, WHOLE_TEXT, place);
  memcpy(&copy[place], &WHOLE_TEXT[place + 1], rest);
  read_copy(copy, TEXT_LENGTH - 1, result);
  for (size_t i = 0; i < sizeof(damaging_bytes); i++) {
    copy[place] = damaging_bytes[i];
    memcpy(&copy[place + 1], &WHOLE_TEXT[place + 1], rest);
    if (damaging_bytes[i] != WHOLE_TEXT[place]) {
      read_copy(copy, TEXT_LENGTH, result);
    }
    memcpy(&copy[place + 1], &WHOLE_TEXT[place], rest + 1);
    read_copy(copy, TEXT_LENGTH + 1, result);
  }
}

/** {@inheritdoc} */
size_t run_damage_unit_tests(void) {
  struct damage_result cut = {.refused_count = 0};
  struct damage_result changed = {.refused_count = 0};
  for (size_t i = 0; i < TEXT_LENGTH; i++) {
    read_copy(WHOLE_TEXT, i, &cut);
    damage_place(i, &changed);
  }
  size_t failure_count = unit_test_size("provenance_read(): copies that were cut off and refused", cut.refused_count, TEXT_LENGTH - 1);
  failure_count += unit_test_size("provenance_read(): cut copies that are a record without settings", cut.without_settings_count, 1);
  failure_count += unit_test_size("provenance_read(): cut copies with a wrong answer", cut.wrong_count, 0);
  failure_count += unit_test_size("provenance_read(): changed copies that have lost their settings", changed.without_settings_count, 0);
  failure_count += unit_test_size("provenance_read(): changed copies that were read as something else", changed.wrong_count, 0);
  bool has_both = (changed.refused_count > 1000 && changed.read_count > 1000);
  failure_count += unit_test_report("provenance_read()", "many changed copies are refused, and many are records", has_both);
  failure_count += (remove(TEST_PATH) != 0);
  return failure_count + (remove("again.txt") != 0);
}
