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
 * @file check_unit_tests.c
 * @brief The tests of records that can't be written.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <file_options.h>
#include <test.h>
#include <test_files.h>
#include "../include/provenance_record.h"
#include "check_unit_tests.h"
#include "planned_hash.h"
#include "test_errors.h"
#include "test_records.h"

/**
 * Where a text stands in a record. Where a record has several, it is the second one.
 */
enum text_place {

  /**
   * An argument of the command line.
   */
  PLACE_ARGUMENT,

  /**
   * The commit.
   */
  PLACE_COMMIT,

  /**
   * The version of the code.
   */
  PLACE_CODE_VERSION,

  /**
   * The name of a line.
   */
  PLACE_LINE_NAME,

  /**
   * The value of a line.
   */
  PLACE_LINE_VALUE,

  /**
   * The path of a file.
   */
  PLACE_PATH,

  /**
   * The role of a file.
   */
  PLACE_ROLE,

  /**
   * The SHA-256 of a file.
   */
  PLACE_FILE_SHA256,

  /**
   * The note of a file.
   */
  PLACE_NOTE,

  /**
   * The SHA-256 of the settings.
   */
  PLACE_SETTINGS_SHA256,
};

/**
 * A text that a record can't have, and what the library says to it.
 */
struct refused_text {

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Where it stands.
   *
   * @var enum text_place place.
   */
  enum text_place place;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The answer.
   *
   * @var enum provenance_status status.
   */
  enum provenance_status status;
};

/**
 * The texts.
 */
static const struct refused_text refused_texts[] = {
  {"an argument that is NULL", PLACE_ARGUMENT, NULL, PROVENANCE_BAD_ARGUMENT},
  {"an argument with a line feed", PLACE_ARGUMENT, "a\nb", PROVENANCE_WRONG_FORM},
  {"an argument with a carriage return", PLACE_ARGUMENT, "a\rb", PROVENANCE_WRONG_FORM},
  {"a commit that is NULL", PLACE_COMMIT, NULL, PROVENANCE_BAD_ARGUMENT},
  {"a commit with a line feed", PLACE_COMMIT, "a\nb", PROVENANCE_WRONG_FORM},
  {"a commit with a carriage return", PLACE_COMMIT, "a\rb", PROVENANCE_WRONG_FORM},
  {"a name that is NULL", PLACE_LINE_NAME, NULL, PROVENANCE_BAD_ARGUMENT},
  {"a name with a line feed", PLACE_LINE_NAME, "a\nb", PROVENANCE_WRONG_FORM},
  {"a name with a carriage return", PLACE_LINE_NAME, "a\rb", PROVENANCE_WRONG_FORM},
  {"a value that is NULL", PLACE_LINE_VALUE, NULL, PROVENANCE_BAD_ARGUMENT},
  {"a value with a line feed", PLACE_LINE_VALUE, "a\nb", PROVENANCE_WRONG_FORM},
  {"a value with a carriage return", PLACE_LINE_VALUE, "a\rb", PROVENANCE_WRONG_FORM},
  {"a path that is NULL", PLACE_PATH, NULL, PROVENANCE_BAD_ARGUMENT},
  {"a path with a line feed", PLACE_PATH, "a\nb", PROVENANCE_WRONG_FORM},
  {"a path with a carriage return", PLACE_PATH, "a\rb", PROVENANCE_WRONG_FORM},
  {"a role that is NULL", PLACE_ROLE, NULL, PROVENANCE_BAD_ARGUMENT},
  {"a role with a line feed", PLACE_ROLE, "a\nb", PROVENANCE_WRONG_FORM},
  {"a role with a carriage return", PLACE_ROLE, "a\rb", PROVENANCE_WRONG_FORM},
  {"an argument with a line feed at its end", PLACE_ARGUMENT, "a\n", PROVENANCE_WRONG_FORM},
  {"an empty name", PLACE_LINE_NAME, "", PROVENANCE_WRONG_FORM},
  {"a name with a colon", PLACE_LINE_NAME, "a:b", PROVENANCE_WRONG_FORM},
  {"the name command", PLACE_LINE_NAME, "command", PROVENANCE_WRONG_FORM},
  {"the name commit", PLACE_LINE_NAME, "commit", PROVENANCE_WRONG_FORM},
  {"the name code_version", PLACE_LINE_NAME, "code_version", PROVENANCE_WRONG_FORM},
  {"the name config_sha256", PLACE_LINE_NAME, "config_sha256", PROVENANCE_WRONG_FORM},
  {"the name input", PLACE_LINE_NAME, "input", PROVENANCE_WRONG_FORM},
  {"the name config", PLACE_LINE_NAME, "config", PROVENANCE_WRONG_FORM},
  {"an empty path", PLACE_PATH, "", PROVENANCE_WRONG_FORM},
  {"an empty role", PLACE_ROLE, "", PROVENANCE_WRONG_FORM},
  {"a role with an opening bracket", PLACE_ROLE, "a(b", PROVENANCE_WRONG_FORM},
  {"a role with a closing bracket", PLACE_ROLE, "a)b", PROVENANCE_WRONG_FORM},
  {"a note with a line feed", PLACE_NOTE, "a\nb", PROVENANCE_WRONG_FORM},
  {"a note with a carriage return", PLACE_NOTE, "a\rb", PROVENANCE_WRONG_FORM},
  {"a note that looks like a role", PLACE_NOTE, "a (b) sha256 c", PROVENANCE_WRONG_FORM},
  {"a note with the beginning of a role", PLACE_NOTE, "a (", PROVENANCE_WRONG_FORM},
  {"a note that begins with a bracket", PLACE_NOTE, "(a)", PROVENANCE_WRONG_FORM},
  {"a version that is NULL", PLACE_CODE_VERSION, NULL, PROVENANCE_BAD_ARGUMENT},
  {"a version that is empty", PLACE_CODE_VERSION, "", PROVENANCE_WRONG_FORM},
  {"a version with 63 digits", PLACE_CODE_VERSION, "123456789012345678901234567890123456789012345678901234567890123", PROVENANCE_WRONG_FORM},
  {"a version with 65 digits", PLACE_CODE_VERSION, "12345678901234567890123456789012345678901234567890123456789012345", PROVENANCE_WRONG_FORM},
  {"a version with an uppercase digit", PLACE_CODE_VERSION, "A234567890123456789012345678901234567890123456789012345678901234", PROVENANCE_WRONG_FORM},
  {"a version with a letter that is no digit", PLACE_CODE_VERSION, "g234567890123456789012345678901234567890123456789012345678901234", PROVENANCE_WRONG_FORM},
  {"the SHA-256 of a file that is NULL", PLACE_FILE_SHA256, NULL, PROVENANCE_BAD_ARGUMENT},
  {"the SHA-256 of a file that is empty", PLACE_FILE_SHA256, "", PROVENANCE_WRONG_FORM},
  {"the SHA-256 of a file with 63 digits", PLACE_FILE_SHA256, "123456789012345678901234567890123456789012345678901234567890123", PROVENANCE_WRONG_FORM},
  {"the SHA-256 of a file with 65 digits", PLACE_FILE_SHA256, "12345678901234567890123456789012345678901234567890123456789012345", PROVENANCE_WRONG_FORM},
  {"the SHA-256 of a file with an uppercase digit", PLACE_FILE_SHA256, "A234567890123456789012345678901234567890123456789012345678901234", PROVENANCE_WRONG_FORM},
  {"the SHA-256 of a file with a letter that is no digit", PLACE_FILE_SHA256, "g234567890123456789012345678901234567890123456789012345678901234", PROVENANCE_WRONG_FORM},
  {"the SHA-256 of other settings", PLACE_SETTINGS_SHA256, MODEL_SHA256, PROVENANCE_WRONG_FORM},
  {"an empty SHA-256 of the settings", PLACE_SETTINGS_SHA256, "", PROVENANCE_WRONG_FORM},
};

/**
 * A record with lists that a test may change.
 */
struct changeable_record {

  /**
   * The record. Its lists are the ones below.
   *
   * @var struct provenance_record record.
   */
  struct provenance_record record;

  /**
   * Its arguments.
   *
   * @var const char *arguments[2].
   */
  const char *arguments[2];

  /**
   * Its lines.
   *
   * @var struct provenance_line lines[2].
   */
  struct provenance_line lines[2];

  /**
   * Its files.
   *
   * @var struct provenance_file files[2].
   */
  struct provenance_file files[2];
};

/**
 * Fill a record that can be written, with two of each.
 *
 * @param struct changeable_record *changeable_out
 *   Receives the record.
 */
static void fill_record(struct changeable_record *changeable_out) {
  changeable_out->record = test_record;
  for (size_t i = 0; i < 2; i++) {
    changeable_out->arguments[i] = test_record.arguments[i];
    changeable_out->lines[i] = test_record.lines[i];
    changeable_out->files[i] = test_record.files[i];
  }
  changeable_out->record.arguments = changeable_out->arguments;
  changeable_out->record.argument_count = 2;
  changeable_out->record.lines = changeable_out->lines;
  changeable_out->record.files = changeable_out->files;
}

/**
 * Put a text into a record.
 *
 * @param struct changeable_record *changeable
 *   The record.
 * @param const struct refused_text *refused
 *   The text and its place.
 */
static void put_text(struct changeable_record *changeable, const struct refused_text *refused) {
  switch (refused->place) {
    case PLACE_ARGUMENT:
      changeable->arguments[1] = refused->text;
      break;
    case PLACE_COMMIT:
      changeable->record.commit = refused->text;
      break;
    case PLACE_CODE_VERSION:
      changeable->record.code_version = refused->text;
      break;
    case PLACE_LINE_NAME:
      changeable->lines[1].name = refused->text;
      break;
    case PLACE_LINE_VALUE:
      changeable->lines[1].value = refused->text;
      break;
    case PLACE_PATH:
      changeable->files[1].path = refused->text;
      break;
    case PLACE_ROLE:
      changeable->files[1].role = refused->text;
      break;
    case PLACE_FILE_SHA256:
      changeable->files[1].sha256 = refused->text;
      break;
    case PLACE_NOTE:
      changeable->files[1].note = refused->text;
      break;
    case PLACE_SETTINGS_SHA256:
      changeable->record.settings_sha256 = refused->text;
      break;
    default:
      break;
  }
}

/**
 * Give what the library has to say about a text.
 *
 * @param const struct refused_text *refused
 *   The text and its place.
 *
 * @return struct provenance_error
 *   The error.
 */
static struct provenance_error expect_error(const struct refused_text *refused) {
  static const struct provenance_error errors[] = {
    [PLACE_ARGUMENT] = {.part = PROVENANCE_PART_COMMAND, .place = 1},
    [PLACE_COMMIT] = {.part = PROVENANCE_PART_COMMIT},
    [PLACE_CODE_VERSION] = {.part = PROVENANCE_PART_CODE_VERSION},
    [PLACE_LINE_NAME] = {.part = PROVENANCE_PART_LINE, .place = 1},
    [PLACE_LINE_VALUE] = {.part = PROVENANCE_PART_LINE, .place = 1},
    [PLACE_PATH] = {.part = PROVENANCE_PART_FILE, .place = 1},
    [PLACE_ROLE] = {.part = PROVENANCE_PART_FILE, .place = 1},
    [PLACE_FILE_SHA256] = {.part = PROVENANCE_PART_FILE, .place = 1},
    [PLACE_NOTE] = {.part = PROVENANCE_PART_FILE, .place = 1},
    [PLACE_SETTINGS_SHA256] = {.part = PROVENANCE_PART_SETTINGS_SHA256},
  };
  struct provenance_error expected = errors[refused->place];
  expected.status = refused->status;
  return expected;
}

/**
 * Check that no call takes a record, and that each one says why and writes nothing.
 *
 * @param const struct provenance_record *record
 *   The record.
 * @param const struct provenance_error *expected
 *   The reason.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused(const struct provenance_record *record, const struct provenance_error *expected) {
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_check_record(record, &error);
  bool is_refused = test_errors_are_as(status, &error, expected);
  size_t failure_count = unit_test_report("provenance_check_record()", "the reason", is_refused);

  error = test_errors_spoil();
  status = provenance_write(record, TEST_PATH, FILE_NOT_SYNCED, &error);
  is_refused = test_errors_are_as(status, &error, expected);
  enum unit_test_find_status find_status = unit_test_find_file(TEST_PATH);
  failure_count += unit_test_report("provenance_write()", "the reason, and no file", is_refused && find_status == UNIT_TEST_NOT_FOUND);

  FILE *stream = tmpfile();
  if (stream == NULL) {
    return failure_count + unit_test_report("tmpfile()", "a stream", false);
  }
  error = test_errors_spoil();
  status = provenance_write_text(record, stream, &error);
  is_refused = test_errors_are_as(status, &error, expected);
  bool is_empty = unit_test_has_stream_bytes(stream, "", 0);
  (void)fclose(stream); // Nothing was written to it.
  return failure_count + unit_test_report("provenance_write_text()", "the reason, and no byte", is_refused && is_empty);
}

/**
 * A record that misses something large, and the part that the library names.
 */
struct incomplete_record {

  /**
   * What is missing.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The record.
   *
   * @var const struct provenance_record *record.
   */
  const struct provenance_record *record;

  /**
   * The part.
   *
   * @var enum provenance_part part.
   */
  enum provenance_part part;
};

/**
 * Check records that miss a whole list or more.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_incomplete_records(void) {
  static const struct provenance_record empty_record = {.commit = NULL};
  struct provenance_record without_arguments = test_record;
  without_arguments.arguments = NULL;
  struct provenance_record without_lines = test_record;
  without_lines.lines = NULL;
  struct provenance_record without_files = test_record;
  without_files.files = NULL;
  struct provenance_record without_settings = test_record;
  without_settings.settings = NULL;
  without_settings.settings_sha256 = SETTINGS_SHA256;
  const struct incomplete_record records[] = {
    {"no record", NULL, PROVENANCE_PART_NONE},
    {"a record that nobody filled", &empty_record, PROVENANCE_PART_COMMIT},
    {"a count without arguments", &without_arguments, PROVENANCE_PART_COMMAND},
    {"a count without lines", &without_lines, PROVENANCE_PART_LINE},
    {"a count without files", &without_files, PROVENANCE_PART_FILE},
    {"a SHA-256 without settings", &without_settings, PROVENANCE_PART_SETTINGS},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(records) / sizeof(records[0]); i++) {
    const struct provenance_error expected = {.status = PROVENANCE_BAD_ARGUMENT, .part = records[i].part};
    unit_test_begin_case(records[i].name);
    failure_count += check_refused(records[i].record, &expected);
  }
  unit_test_end_case();
  return failure_count;
}

/** {@inheritdoc} */
size_t run_check_unit_tests(void) {
  size_t failure_count = test_incomplete_records();
  for (size_t i = 0; i < sizeof(refused_texts) / sizeof(refused_texts[0]); i++) {
    struct changeable_record changeable;
    fill_record(&changeable);
    put_text(&changeable, &refused_texts[i]);
    const struct provenance_error expected = expect_error(&refused_texts[i]);
    unit_test_begin_case(refused_texts[i].name);
    failure_count += check_refused(&changeable.record, &expected);
  }
  unit_test_end_case();

  // A caller that wants only the status gives no error.
  static const struct provenance_record empty_record = {.commit = NULL};
  enum provenance_status status = provenance_check_record(&empty_record, NULL);
  failure_count += unit_test_report("provenance_check_record()", "no error wanted", status == PROVENANCE_BAD_ARGUMENT);

  const struct provenance_error too_large = {.status = PROVENANCE_TOO_LARGE, .part = PROVENANCE_PART_SETTINGS};
  struct provenance_error error = test_errors_spoil();
  plan_refused_hash();
  status = provenance_check_record(&test_record, &error);
  failure_count += test_errors_report("provenance_check_record()", "settings that are too long for a SHA-256", status, &error, &too_large);

  error = test_errors_spoil();
  const struct provenance_error nothing = {.status = PROVENANCE_OK};
  status = provenance_check_record(&test_record, &error);
  return failure_count + test_errors_report("provenance_check_record()", "a record that can be written", status, &error, &nothing);
}
