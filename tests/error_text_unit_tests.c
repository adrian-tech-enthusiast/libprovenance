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
 * @file error_text_unit_tests.c
 * @brief The tests of the sentence of an error: one for each shape that an error can have.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/provenance.h"
#include "error_text_unit_tests.h"

/**
 * The first numbers that are no status and no part.
 */
#define STATUS_COUNT 13
#define PART_COUNT 10

/**
 * What a file has that a record can't hold.
 */
#define WRONG_FILE "has an empty path or role, a line break, a bracket in its role or at the start of a word of its note, or a SHA-256 that is none."

/**
 * An error, and its sentence.
 */
struct text_case {

  /**
   * What the error is about.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The error.
   *
   * @var struct provenance_error error.
   */
  struct provenance_error error;

  /**
   * The sentence.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every shape: a text of the caller, a line of a file, an answer of the system, and a status with
 * nothing more to say.
 */
static const struct text_case text_cases[] = {
  {"no refusal", {.status = PROVENANCE_OK}, ""},
  {"the first argument is NULL", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_COMMAND}, "text 1 of the command line, counted from 1, is NULL."},
  {"a line break in the third argument", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_COMMAND, .place = 2}, "text 3 of the command line, counted from 1, has a line break."},
  {"no commit", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_COMMIT}, "the commit is NULL."},
  {"a line break in the commit", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_COMMIT}, "the commit has a line break."},
  {"no version of the code", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_CODE_VERSION}, "the version of the code is NULL."},
  {"a wrong version of the code", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_CODE_VERSION}, "the version of the code isn't a SHA-256 of 64 hexadecimal digits in lowercase."},
  {"settings that were changed", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_SETTINGS}, "the text of the settings doesn't have the SHA-256 that the file names: one of the two was changed, or the file was cut off."},
  {"a failed read without its number", {.status = PROVENANCE_READ_FAILED}, "a file can't be read."},
  {"the SHA-256 of other settings", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_SETTINGS_SHA256}, "the SHA-256 of the settings isn't the one of their text."},
  {"a SHA-256 without settings", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_SETTINGS}, "the text of the settings is NULL, and there is a SHA-256 for it."},
  {"an own line without a value", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_LINE, .place = 1}, "line 2 of the program's own, counted from 1, is NULL, or one of its texts is."},
  {"an own line with a wrong name", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_LINE}, "line 1 of the program's own, counted from 1, has a line break, or a name that is empty, has a colon or belongs to the library."},
  {"a file without a path", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_FILE, .place = 3}, "file 4 of the record, counted from 1, is NULL, or one of its texts is."},
  {"a file with a wrong role", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_FILE}, "file 1 of the record, counted from 1, " WRONG_FILE},
  {"no file for the list", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_GIVEN_FILE}, "the file of this call is NULL, or one of its texts is."},
  {"a wrong file for the list", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_GIVEN_FILE}, "the file of this call " WRONG_FILE},
  {"no list", {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_LIST}, "the list of files is NULL: there may have been no memory for it."},
  {"a file with a zero byte", {.status = PROVENANCE_WRONG_FORM}, "the file holds a zero byte, and a record is a text."},
  {"line 1", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_COMMAND, .line = 1}, "the reading stopped at line 1 of the file: the line 'command: ' is missing or wrong."},
  {"line 2", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_COMMIT, .line = 2}, "the reading stopped at line 2 of the file: the line 'commit: ' is missing or wrong."},
  {"line 3", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_CODE_VERSION, .line = 3}, "the reading stopped at line 3 of the file: the line 'code_version: ' with a SHA-256 is missing or wrong."},
  {"the line of the settings' SHA-256", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_SETTINGS_SHA256, .line = 4}, "the reading stopped at line 4 of the file: the line 'config_sha256: ' with the SHA-256 of the settings is missing or wrong."},
  {"an own line of the file", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_LINE, .place = 1, .line = 6}, "the reading stopped at line 6 of the file: a line 'name: value' of the program's own is missing or wrong."},
  {"the line of a file", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_FILE, .place = 2, .line = 7}, "the reading stopped at line 7 of the file: a line 'input: path (role) sha256 digits' is missing or wrong."},
  {"the line of the settings", {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_SETTINGS, .line = 8}, "the reading stopped at line 8 of the file: the line 'config:' in front of the settings is missing or wrong."},
  {"a read that the system refused", {.status = PROVENANCE_READ_FAILED, .system_error = EACCES}, "a file can't be read. The system says: Permission denied."},
  {"a write that the system refused", {.status = PROVENANCE_WRITE_FAILED, .system_error = ENOSPC}, "the file of the record can't be written. The system says: No space left on device."},
  {"a write without a number", {.status = PROVENANCE_WRITE_FAILED}, "the file of the record can't be written."},
  {"a name that may not be on the disk", {.status = PROVENANCE_NAME_NOT_SYNCED, .system_error = EIO}, "the record is written, but the name of its file may not be on the disk. The system says: Input/output error."},
  {"a missing file", {.status = PROVENANCE_MISSING, .system_error = ENOENT}, "there is no such file or folder."},
  {"a pipe", {.status = PROVENANCE_WRONG_KIND, .system_error = EINVAL}, "the path leads to a folder, a pipe or a device, and not to a file."},
  {"a wrong call without a part", {.status = PROVENANCE_BAD_ARGUMENT}, "the call is wrong: a pointer is NULL, a limit is 0, or a value is none of its enum."},
  {"no memory", {.status = PROVENANCE_NO_MEMORY}, "there is not enough memory."},
  {"a file that changed", {.status = PROVENANCE_FILE_CHANGED}, "a file has changed since it was read."},
  {"a number that is no part", {.status = PROVENANCE_WRONG_FORM, .part = (enum provenance_part)PART_COUNT}, "a text doesn't have the form that a record needs."},
};

/**
 * Tell whether the sentence of an error is whole and alone in its room.
 *
 * @param const struct provenance_error *error
 *   The error, which is a refusal.
 *
 * @return bool
 *   True when it begins with a small letter, ends with a point, and leaves room behind it.
 */
static bool is_whole_sentence(const struct provenance_error *error) {
  char text[PROVENANCE_ERROR_TEXT_SIZE];
  memset(text, '#', sizeof(text));
  provenance_error_text(error, text);
  const char *end = memchr(text, '\0', sizeof(text));
  if (end == NULL || end == text) {
    return false;
  }
  bool begins_small = text[0] >= 'a' && text[0] <= 'z';
  return begins_small && end < &text[sizeof(text) - 1] && end[-1] == '.';
}

/**
 * Write a sentence for every status with every part and the largest numbers.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_room(void) {
  int wrong_count = 0;
  for (size_t i = 0; i < (STATUS_COUNT + 1) * (PART_COUNT + 1) * 2; i++) {
    size_t status = i / 2 / (PART_COUNT + 1);
    struct provenance_error error = {.status = (enum provenance_status)status, .part = (enum provenance_part)(i / 2 % (PART_COUNT + 1)), .place = SIZE_MAX - 1, .system_error = EIO};
    error.line = (i % 2 == 0) ? 0 : SIZE_MAX;
    if (status != PROVENANCE_OK && !is_whole_sentence(&error)) {
      printf("  Status %zu, part %d, line %zu: the sentence isn't whole.\n", status, (int)error.part, error.line);
      wrong_count++;
    }
  }
  return unit_test_report("provenance_error_text()", "each sentence has room, begins with a small letter and ends with a point", wrong_count == 0);
}

/**
 * Ask for the sentences of calls that were refused, and not of an error that the test has filled.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_calls(void) {
  char text[PROVENANCE_ERROR_TEXT_SIZE];
  struct provenance_error error;
  struct provenance_reading *reading = NULL;
  enum provenance_status status = provenance_read("no-such-folder/no-such-file", PROVENANCE_NO_LIMIT, &reading, &error);
  size_t failure_count = unit_test_report("provenance_read()", "a file that isn't there", status == PROVENANCE_MISSING);
  provenance_error_text(&error, text);
  failure_count += unit_test_text("provenance_error_text(): the file of a call isn't there", text, "there is no such file or folder.");
  const struct provenance_file file = {.path = "a", .role = "b (c)", .sha256 = ""};
  struct provenance_files *files = provenance_files_create();
  status = provenance_files_add(files, &file, &error);
  provenance_files_destroy(&files);
  failure_count += unit_test_report("provenance_files_add()", "a role with a bracket", status == PROVENANCE_WRONG_FORM);
  provenance_error_text(&error, text);
  failure_count += unit_test_text("provenance_error_text(): the file of a call has a wrong role", text, "the file of this call " WRONG_FILE);
  status = provenance_files_add(files, &file, &error);
  failure_count += unit_test_report("provenance_files_add()", "a list that was destroyed", status == PROVENANCE_BAD_ARGUMENT);
  provenance_error_text(&error, text);
  return failure_count + unit_test_text("provenance_error_text(): a call has no list", text, "the list of files is NULL: there may have been no memory for it.");
}

/** {@inheritdoc} */
size_t run_error_text_unit_tests(void) {
  size_t failure_count = 0;
  char text[PROVENANCE_ERROR_TEXT_SIZE];
  for (size_t i = 0; i < sizeof(text_cases) / sizeof(text_cases[0]); i++) {
    unit_test_begin_case(text_cases[i].name);
    memset(text, '#', sizeof(text));
    provenance_error_text(&text_cases[i].error, text);
    failure_count += unit_test_text("provenance_error_text()", text, text_cases[i].expected);
  }
  unit_test_end_case();
  memset(text, '#', sizeof(text));
  provenance_error_text(NULL, text);
  failure_count += unit_test_text("provenance_error_text(): no error", text, "");
  failure_count += check_room();
  return failure_count + check_refused_calls();
}
