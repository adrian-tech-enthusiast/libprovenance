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
 * @file read_unit_tests.c
 * @brief The tests of reading a record.
 */

/**
 * For mkfifo(): plain C has no pipes.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <file_options.h>
#include <test.h>
#include <test_files.h>
#include "../include/provenance_record.h"
#include "planned_hash.h"
#include "read_unit_tests.h"
#include "test_errors.h"
#include "test_records.h"

/**
 * The line of a file without its end, for the damaged ones.
 */
#define FILE_BEGINNING "input: a (b) sha256 "

/**
 * A text that is no record, and where the reading stops.
 */
struct refused_file {

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The part that should be there.
   *
   * @var enum provenance_part part.
   */
  enum provenance_part part;

  /**
   * Which one of several.
   *
   * @var size_t place.
   */
  size_t place;

  /**
   * The line.
   *
   * @var size_t line.
   */
  size_t line;
};

/**
 * The texts.
 */
static const struct refused_file refused_files[] = {
  {"an empty file", "", PROVENANCE_PART_COMMAND, 0, 1},
  {"a first line without an end", "command: a", PROVENANCE_PART_COMMAND, 0, 1},
  {"another first line", "a\n" COMMIT_LINE VERSION_LINE, PROVENANCE_PART_COMMAND, 0, 1},
  {"a command without a space", "command:a\n" COMMIT_LINE VERSION_LINE, PROVENANCE_PART_COMMAND, 0, 1},
  {"a command with a carriage return", "command: a\r\n" COMMIT_LINE VERSION_LINE, PROVENANCE_PART_COMMAND, 0, 1},
  {"no second line", COMMAND_LINE, PROVENANCE_PART_COMMIT, 0, 2},
  {"another second line", COMMAND_LINE VERSION_LINE, PROVENANCE_PART_COMMIT, 0, 2},
  {"a commit without a space", COMMAND_LINE "commit:a\n" VERSION_LINE, PROVENANCE_PART_COMMIT, 0, 2},
  {"a commit with a carriage return", COMMAND_LINE "commit: a\r\n" VERSION_LINE, PROVENANCE_PART_COMMIT, 0, 2},
  {"no third line", COMMAND_LINE COMMIT_LINE, PROVENANCE_PART_CODE_VERSION, 0, 3},
  {"a version that is no SHA-256", COMMAND_LINE COMMIT_LINE "code_version: 1\n", PROVENANCE_PART_CODE_VERSION, 0, 3},
  {"a third line without an end", COMMAND_LINE COMMIT_LINE "code_version: " CODE_VERSION, PROVENANCE_PART_CODE_VERSION, 0, 3},
  {"a settings' SHA-256 that is none", HEAD "config_sha256: 1\n" SETTINGS_LINES, PROVENANCE_PART_SETTINGS_SHA256, 0, 4},
  {"a settings' SHA-256 without a space", HEAD "config_sha256:" SETTINGS_SHA256 "\n" SETTINGS_LINES, PROVENANCE_PART_SETTINGS_SHA256, 0, 4},
  {"settings with another SHA-256", HEAD "config_sha256: " MODEL_SHA256 "\n" SEED_LINE SETTINGS_LINES, PROVENANCE_PART_SETTINGS, 0, 0},
  {"settings that go on", WHOLE_TEXT "\n", PROVENANCE_PART_SETTINGS, 0, 0},
  {"a SHA-256 without settings", HEAD SETTINGS_SHA256_LINE SEED_LINE, PROVENANCE_PART_SETTINGS, 0, 6},
  {"settings without a SHA-256", HEAD SEED_LINE SETTINGS_LINES, PROVENANCE_PART_SETTINGS_SHA256, 0, 5},
  {"a text behind the name of the settings", HEAD SETTINGS_SHA256_LINE "config: a\n" SETTINGS, PROVENANCE_PART_SETTINGS, 0, 5},
  {"the name of the settings without an end", HEAD SETTINGS_SHA256_LINE "config:", PROVENANCE_PART_LINE, 0, 5},
  {"a second SHA-256 of the settings", HEAD SETTINGS_SHA256_LINE SETTINGS_SHA256_LINE SETTINGS_LINES, PROVENANCE_PART_LINE, 0, 5},
  {"a late SHA-256 of the settings", HEAD SEED_LINE SETTINGS_SHA256_LINE SETTINGS_LINES, PROVENANCE_PART_LINE, 1, 5},
  {"a second commit", HEAD COMMIT_LINE, PROVENANCE_PART_LINE, 0, 4},
  {"an own line without a colon", HEAD SEED_LINE "a\n", PROVENANCE_PART_LINE, 1, 5},
  {"an own line without a space", HEAD "a:b\n", PROVENANCE_PART_LINE, 0, 4},
  {"an own line without a name", HEAD ": b\n", PROVENANCE_PART_LINE, 0, 4},
  {"an own line without an end", HEAD "a: b", PROVENANCE_PART_LINE, 0, 4},
  {"an own line with a carriage return", HEAD "a: b\r\n", PROVENANCE_PART_LINE, 0, 4},
  {"an empty line", HEAD "\n", PROVENANCE_PART_LINE, 0, 4},
  {"a file without a space behind its name", HEAD "input:a (b) sha256 " MODEL_SHA256 "\n", PROVENANCE_PART_FILE, 0, 4},
  {"a file without a role", HEAD "input: a sha256 " MODEL_SHA256 "\n", PROVENANCE_PART_FILE, 0, 4},
  {"a file whose role has no end", HEAD "input: a (b sha256 " MODEL_SHA256 "\n", PROVENANCE_PART_FILE, 0, 4},
  {"a file without a path", HEAD "input:  (b) sha256 " MODEL_SHA256 "\n", PROVENANCE_PART_FILE, 0, 4},
  {"a file with an empty role", HEAD "input: a () sha256 " MODEL_SHA256 "\n", PROVENANCE_PART_FILE, 0, 4},
  {"a file without a SHA-256", HEAD FILE_BEGINNING "\n", PROVENANCE_PART_FILE, 0, 4},
  {"a file whose SHA-256 is none", HEAD FILE_BEGINNING "1 a\n", PROVENANCE_PART_FILE, 0, 4},
  {"a file with a space at its end", HEAD FILE_BEGINNING MODEL_SHA256 " \n", PROVENANCE_PART_FILE, 0, 4},
  {"a file with a carriage return at its end", HEAD FILE_BEGINNING MODEL_SHA256 " a\r\n", PROVENANCE_PART_FILE, 0, 4},
  {"a second file without an end", HEAD MODEL_LINE FILE_BEGINNING MODEL_SHA256, PROVENANCE_PART_FILE, 1, 5},
  {"an own line behind a file", HEAD MODEL_LINE SEED_LINE, PROVENANCE_PART_FILE, 1, 5},
  {"an own line between a file and the settings", HEAD SETTINGS_SHA256_LINE MODEL_LINE SEED_LINE SETTINGS_LINES, PROVENANCE_PART_SETTINGS, 0, 6},
};

/**
 * Read a path that gives no record.
 *
 * @param const char *path
 *   The path.
 * @param size_t max_length
 *   The limit.
 * @param const struct provenance_error *expected
 *   What the call says.
 *
 * @return bool
 *   True when it says so, and gives no reading.
 */
static bool refuses_path(const char *path, size_t max_length, const struct provenance_error *expected) {
  struct provenance_error error = test_errors_spoil();

  // The call has to take away what stood there before.
  void *earlier_value = &error;
  struct provenance_reading *reading = earlier_value;
  enum provenance_status status = provenance_read(path, max_length, &reading, &error);
  return reading == NULL && test_errors_are_as(status, &error, expected);
}

/**
 * Read texts that are no record.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_refused_files(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(refused_files) / sizeof(refused_files[0]); i++) {
    const struct refused_file *file = &refused_files[i];
    const struct provenance_error expected = {.status = PROVENANCE_WRONG_FORM, .part = file->part, .place = file->place, .line = file->line};
    failure_count += unit_test_write_text(TEST_PATH, file->text);
    bool is_refused = refuses_path(TEST_PATH, PROVENANCE_NO_LIMIT, &expected);
    unit_test_begin_case(file->name);
    failure_count += unit_test_report("provenance_read()", "the part and the line", is_refused);
  }
  unit_test_end_case();
  return failure_count;
}

/**
 * Read paths and limits that give no text.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_refused_calls(void) {
  const struct provenance_error missing = {.status = PROVENANCE_MISSING, .system_error = ENOENT};
  bool is_right = refuses_path("missing.txt", PROVENANCE_NO_LIMIT, &missing);
  size_t failure_count = unit_test_report("provenance_read()", "a missing file", is_right);
  const struct provenance_error folder = {.status = PROVENANCE_WRONG_KIND, .system_error = EISDIR};
  is_right = refuses_path(".", PROVENANCE_NO_LIMIT, &folder);
  failure_count += unit_test_report("provenance_read()", "a folder", is_right);
  const struct provenance_error device = {.status = PROVENANCE_WRONG_KIND, .system_error = EINVAL};
  is_right = refuses_path("/dev/null", PROVENANCE_NO_LIMIT, &device);
  failure_count += unit_test_report("provenance_read()", "a device", is_right);
  failure_count += (mkfifo("pipe", S_IRUSR | S_IWUSR) != 0);
  is_right = refuses_path("pipe", PROVENANCE_NO_LIMIT, &device);
  failure_count += unit_test_report("provenance_read()", "a pipe without a writer", is_right);
  failure_count += (remove("pipe") != 0);

  size_t length = strlen(WHOLE_TEXT);
  failure_count += unit_test_write_text(TEST_PATH, WHOLE_TEXT);
  const struct provenance_error too_large = {.status = PROVENANCE_TOO_LARGE};
  is_right = refuses_path(TEST_PATH, length - 1, &too_large);
  failure_count += unit_test_report("provenance_read()", "a file above the limit", is_right);
  const struct provenance_error wrong_call = {.status = PROVENANCE_BAD_ARGUMENT};
  is_right = refuses_path(TEST_PATH, 0, &wrong_call);
  failure_count += unit_test_report("provenance_read()", "a limit of 0", is_right);
  is_right = refuses_path(NULL, PROVENANCE_NO_LIMIT, &wrong_call);
  failure_count += unit_test_report("provenance_read()", "no path", is_right);
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_read(TEST_PATH, PROVENANCE_NO_LIMIT, NULL, &error);
  failure_count += test_errors_report("provenance_read()", "no place for the reading", status, &error, &wrong_call);

  const struct provenance_error long_settings = {.status = PROVENANCE_TOO_LARGE, .part = PROVENANCE_PART_SETTINGS};
  plan_refused_hash();
  is_right = refuses_path(TEST_PATH, PROVENANCE_NO_LIMIT, &long_settings);
  failure_count += unit_test_report("provenance_read()", "settings that are too long for a SHA-256", is_right);

  failure_count += unit_test_write_bytes(TEST_PATH, WHOLE_TEXT, length + 1);
  const struct provenance_error zero_byte = {.status = PROVENANCE_WRONG_FORM};
  is_right = refuses_path(TEST_PATH, PROVENANCE_NO_LIMIT, &zero_byte);
  return failure_count + unit_test_report("provenance_read()", "a zero byte", is_right);
}

/**
 * Look at every fact of a record that was read.
 *
 * @param const struct provenance_record *record
 *   The record of WHOLE_TEXT.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_facts(const struct provenance_record *record) {
  bool is_right = test_records_are_same(record, &test_record);
  size_t failure_count = unit_test_report("provenance_read()", "every fact of a record", is_right);
  failure_count += unit_test_size("provenance_read(): the whole command is one argument", record->argument_count, 1);
  failure_count += unit_test_text("provenance_read(): this argument", record->arguments[0], "./model train --data prices (new).csv");
  failure_count += unit_test_text("provenance_read(): a path with a bracket", record->files[0].path, "prices (new).csv");
  failure_count += unit_test_text("provenance_read(): a file without a note", record->files[1].note, "");
  failure_count += unit_test_text("provenance_read(): the SHA-256 of the settings", record->settings_sha256, SETTINGS_SHA256);
  const char *value = provenance_find_value(record, "seed");
  failure_count += unit_test_text("provenance_find_value(): the first line", value, "7");
  value = provenance_find_value(record, "taken from");
  failure_count += unit_test_text("provenance_find_value(): the last line", value, "https://example.com/a: b (c)");
  const void *pointer = provenance_find_value(record, "see");
  failure_count += unit_test_null("provenance_find_value(): a name that isn't there", pointer);
  pointer = provenance_find_value(record, "commit");
  failure_count += unit_test_null("provenance_find_value(): a line of the library", pointer);
  pointer = provenance_find_value(record, NULL);
  failure_count += unit_test_null("provenance_find_value(): no name", pointer);
  pointer = provenance_find_value(NULL, "seed");
  return failure_count + unit_test_null("provenance_find_value(): no record", pointer);
}

/**
 * Read a record, look at it, and free it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_whole_record(void) {
  size_t length = strlen(WHOLE_TEXT);
  size_t failure_count = unit_test_write_text(TEST_PATH, WHOLE_TEXT);
  const struct provenance_error nothing = {.status = PROVENANCE_OK};
  struct provenance_error error = test_errors_spoil();
  struct provenance_reading *reading = NULL;
  enum provenance_status status = provenance_read(TEST_PATH, length, &reading, &error);
  failure_count += test_errors_report("provenance_read()", "a file as large as the limit", status, &error, &nothing);
  const struct provenance_record *record = provenance_reading_record(reading);
  if (record == NULL) {
    return failure_count + unit_test_report("provenance_reading_record()", "the record", false);
  }
  failure_count += check_facts(record);
  status = provenance_write(record, "again.txt", FILE_NOT_SYNCED, NULL);
  failure_count += unit_test_report("provenance_write()", "a record that was read", status == PROVENANCE_OK);
  failure_count += unit_test_file_text("provenance_write(): the same bytes again", "again.txt", WHOLE_TEXT);
  failure_count += (remove("again.txt") != 0);

  provenance_reading_destroy(&reading);
  failure_count += unit_test_null("provenance_reading_destroy(): the pointer", reading);
  provenance_reading_destroy(&reading);
  provenance_reading_destroy(NULL);
  const void *pointer = provenance_reading_record(NULL);
  return failure_count + unit_test_null("provenance_reading_record(): no reading", pointer);
}

/**
 * Read a record without arguments, lines, files and settings.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_small_record(void) {
  size_t failure_count = unit_test_write_text(TEST_PATH, "command:\ncommit: \n" VERSION_LINE);
  struct provenance_reading *reading = NULL;
  enum provenance_status status = provenance_read(TEST_PATH, PROVENANCE_NO_LIMIT, &reading, NULL);
  failure_count += unit_test_report("provenance_read()", "a small record, and no error wanted", status == PROVENANCE_OK);
  const struct provenance_record *record = provenance_reading_record(reading);
  if (record == NULL) {
    return failure_count + unit_test_report("provenance_reading_record()", "the small record", false);
  }
  const struct provenance_record expected = {.commit = "", .code_version = CODE_VERSION};
  bool is_right = test_records_are_same(record, &expected);
  failure_count += unit_test_report("provenance_read()", "every fact of a small record", is_right);
  failure_count += unit_test_size("provenance_read(): an empty command has no argument", record->argument_count, 0);
  failure_count += unit_test_null("provenance_read(): no SHA-256 without settings", record->settings_sha256);
  provenance_reading_destroy(&reading);
  return failure_count;
}

/**
 * Look for a name that two lines of a record have.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_double_name(void) {
  static const struct provenance_line lines[] = {{.name = "a", .value = "1"}, {.name = "b", .value = "2"}, {.name = "b", .value = "3"}};
  const struct provenance_record record = {.commit = "", .code_version = CODE_VERSION, .lines = lines, .line_count = 3};
  const char *value = provenance_find_value(&record, "b");
  return unit_test_text("provenance_find_value(): the first one of two lines with one name", value, "2");
}

/** {@inheritdoc} */
size_t run_read_unit_tests(void) {
  size_t failure_count = test_whole_record();
  failure_count += test_small_record();
  failure_count += test_double_name();
  failure_count += test_refused_files();
  failure_count += test_refused_calls();
  return failure_count + (remove(TEST_PATH) != 0);
}
