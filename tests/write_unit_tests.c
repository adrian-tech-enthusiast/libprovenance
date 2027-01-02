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
 * @file write_unit_tests.c
 * @brief The tests of the file of a record.
 */

/**
 * For setrlimit() and sigaction(): plain C has no limit for the size of a file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <sys/resource.h>
#include <file_draft.h>
#include <file_options.h>
#include <file_status_codes.h>
#include <test.h>
#include <test_files.h>
#include "../include/provenance_record.h"
#include "planned_write.h"
#include "test_errors.h"
#include "test_records.h"
#include "write_unit_tests.h"

/**
 * What an earlier run has left at the path.
 */
#define EARLIER_TEXT "an earlier file\n"

/**
 * The settings of a record that is larger than the system allows, and the limit.
 */
#define LARGE_SIZE 20000
#define ALLOWED_SIZE 8192

/**
 * A record, and its file.
 */
struct written_record {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The record.
   *
   * @var struct provenance_record record.
   */
  struct provenance_record record;

  /**
   * The file.
   *
   * @var const char *text.
   */
  const char *text;
};

/**
 * An answer of libfile, and the one that the caller gets.
 */
struct file_answer {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The answer of libfile.
   *
   * @var enum file_status file_status.
   */
  enum file_status file_status;

  /**
   * What the caller gets.
   *
   * @var enum provenance_status status.
   */
  enum provenance_status status;

  /**
   * The number of the system that comes with it, when libfile gives EIO.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * Lists with one thing in each, for the small records.
 */
static const char *const one_argument[] = {"./model"};
static const char *const empty_arguments[] = {"", ""};
static const struct provenance_line empty_line[] = {{.name = "a name", .value = ""}};
static const struct provenance_file odd_file[] = {{.path = " (a) sha256 b: ", .role = " a role ", .sha256 = MODEL_SHA256, .note = " a(b) "}};
static const struct provenance_file file_with_empty_note[] = {{.path = "a", .role = "b", .sha256 = MODEL_SHA256, .note = ""}};

/**
 * The records.
 */
static const struct written_record records[] = {
  {"the command and the code alone", {.arguments = one_argument, .argument_count = 1, .commit = "3f2a91c0", .code_version = CODE_VERSION}, "command: ./model\ncommit: 3f2a91c0\n" VERSION_LINE},
  {"no arguments and no commit", {.commit = "", .code_version = CODE_VERSION}, "command:\ncommit: \n" VERSION_LINE},
  {"two empty arguments", {.arguments = empty_arguments, .argument_count = 2, .commit = "", .code_version = CODE_VERSION}, "command:  \ncommit: \n" VERSION_LINE},
  {"a line without a value", {.commit = "a", .code_version = CODE_VERSION, .lines = empty_line, .line_count = 1}, "command:\ncommit: a\n" VERSION_LINE "a name: \n"},
  {"a file with odd texts", {.commit = "a", .code_version = CODE_VERSION, .files = odd_file, .file_count = 1}, "command:\ncommit: a\n" VERSION_LINE "input:  (a) sha256 b:  ( a role ) sha256 " MODEL_SHA256 "  a(b) \n"},
  {"a file with an empty note", {.commit = "a", .code_version = CODE_VERSION, .files = file_with_empty_note, .file_count = 1}, "command:\ncommit: a\n" VERSION_LINE "input: a (b) sha256 " MODEL_SHA256 "\n"},
  {"settings without a line feed at the end", {.commit = "a", .code_version = CODE_VERSION, .settings = "a\r\nconfig:\nb"}, "command:\ncommit: a\n" VERSION_LINE "config_sha256: a9148531ae431bfba8c106a286b14b11ecea4ea6ae5b315510ec68cc392ad107\nconfig:\na\r\nconfig:\nb"},
  {"empty settings", {.commit = "a", .code_version = CODE_VERSION, .settings = ""}, "command:\ncommit: a\n" VERSION_LINE "config_sha256: e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855\nconfig:\n"},
};

/**
 * Every answer of libfile but the good one.
 */
static const struct file_answer file_answers[] = {
  {"a wrong argument", FILE_BAD_ARGUMENT, PROVENANCE_BAD_ARGUMENT, 0},
  {"no memory", FILE_NO_MEMORY, PROVENANCE_NO_MEMORY, 0},
  {"a file that is too large", FILE_TOO_LARGE, PROVENANCE_TOO_LARGE, 0},
  {"a wrong form", FILE_WRONG_FORM, PROVENANCE_WRONG_FORM, 0},
  {"a read that failed", FILE_READ_FAILED, PROVENANCE_READ_FAILED, EIO},
  {"a write that failed", FILE_WRITE_FAILED, PROVENANCE_WRITE_FAILED, EIO},
  {"a writer that failed", FILE_CALLBACK_FAILED, PROVENANCE_WRITE_FAILED, EIO},
  {"a missing file", FILE_MISSING, PROVENANCE_MISSING, EIO},
  {"a file that is there already", FILE_ALREADY_THERE, PROVENANCE_WRITE_FAILED, EIO},
  {"a wrong kind", FILE_WRONG_KIND, PROVENANCE_WRONG_KIND, EIO},
  {"a file in use", FILE_IN_USE, PROVENANCE_IN_USE, 0},
  {"a drive without locks", FILE_NO_LOCKS, PROVENANCE_WRITE_FAILED, EIO},
  {"a file that was replaced", FILE_REPLACED, PROVENANCE_WRITE_FAILED, EIO},
  {"a name that may not be on the disk", FILE_NAME_NOT_SYNCED, PROVENANCE_NAME_NOT_SYNCED, EIO},
};

/**
 * Write a record to a path and to a stream, and compare both with a text.
 *
 * @param const struct provenance_record *record
 *   The record.
 * @param const char *text
 *   The text.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_both(const struct provenance_record *record, const char *text) {
  const struct provenance_error nothing = {.status = PROVENANCE_OK};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_write(record, TEST_PATH, FILE_NOT_SYNCED, &error);
  size_t failure_count = test_errors_report("provenance_write()", "no error", status, &error, &nothing);
  failure_count += unit_test_file_text("provenance_write(): the file", TEST_PATH, text);
  failure_count += (remove(TEST_PATH) != 0);

  FILE *stream = tmpfile();
  if (stream == NULL) {
    return failure_count + unit_test_report("tmpfile()", "a stream", false);
  }
  error = test_errors_spoil();
  status = provenance_write_text(record, stream, &error);
  failure_count += test_errors_report("provenance_write_text()", "no error", status, &error, &nothing);
  failure_count += unit_test_stream_text("provenance_write_text(): the bytes", stream, text);
  failure_count += (fclose(stream) != 0);
  return failure_count;
}

/**
 * Check a call that can't write, with an earlier file at the path.
 *
 * @param const struct provenance_record *record
 *   The record.
 * @param const struct provenance_error *expected
 *   What the call says.
 *
 * @return bool
 *   True when it says so, and the earlier file is as it was.
 */
static bool keeps_earlier_file(const struct provenance_record *record, const struct provenance_error *expected) {
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_write(record, TEST_PATH, FILE_NOT_SYNCED, &error);
  bool is_refused = test_errors_are_as(status, &error, expected);
  size_t length = strlen(EARLIER_TEXT);
  return is_refused && unit_test_has_file_bytes(TEST_PATH, EARLIER_TEXT, length);
}

/**
 * Write a record that doesn't fit, as on a full disk: the system refuses a file above a limit.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_full_disk(void) {
  static char settings[LARGE_SIZE];
  for (size_t i = 0; i < LARGE_SIZE - 1; i++) {
    settings[i] = 'a';
  }
  struct provenance_record record = test_record;
  record.settings = settings;

  // Without this, the system ends the program at the limit.
  const struct sigaction ignoring = {.sa_handler = SIG_IGN};
  struct sigaction earlier_action;
  struct rlimit earlier_limit;
  if (sigaction(SIGXFSZ, &ignoring, &earlier_action) != 0 || getrlimit(RLIMIT_FSIZE, &earlier_limit) != 0) {
    return unit_test_report("getrlimit()", "the limit of a file", false);
  }
  struct rlimit limit = earlier_limit;
  limit.rlim_cur = ALLOWED_SIZE;
  size_t failure_count = (setrlimit(RLIMIT_FSIZE, &limit) != 0);
  const struct provenance_error expected = {.status = PROVENANCE_WRITE_FAILED, .system_error = EFBIG};
  bool is_kept = keeps_earlier_file(&record, &expected);
  failure_count += (setrlimit(RLIMIT_FSIZE, &earlier_limit) != 0);
  failure_count += (sigaction(SIGXFSZ, &earlier_action, NULL) != 0);
  return failure_count + unit_test_report("provenance_write()", "a full disk leaves the earlier file", is_kept);
}

/**
 * Write a record while a draft of somebody else has the path.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_file_in_use(void) {
  struct file_draft *draft = NULL;
  enum file_status file_status = file_draft_start(TEST_PATH, &draft, NULL);
  const struct provenance_error expected = {.status = PROVENANCE_IN_USE};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_write(&test_record, TEST_PATH, FILE_NOT_SYNCED, &error);
  bool is_in_use = (status == expected.status && error.status == expected.status);
  size_t failure_count = unit_test_report("provenance_write()", "another program writes the same file", file_status == FILE_OK && is_in_use);
  file_status = file_draft_abandon(&draft, NULL);
  return failure_count + (file_status != FILE_OK);
}

/**
 * Give every answer of libfile once.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_file_answers(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(file_answers) / sizeof(file_answers[0]); i++) {
    const struct provenance_error expected = {.status = file_answers[i].status, .system_error = file_answers[i].system_error};
    struct provenance_error error = test_errors_spoil();
    plan_write(file_answers[i].file_status, EIO);
    enum provenance_status status = provenance_write(&test_record, TEST_PATH, FILE_SYNCED, &error);
    unit_test_begin_case(file_answers[i].name);
    failure_count += test_errors_report("provenance_write()", "its status", status, &error, &expected);
  }
  unit_test_end_case();
  enum file_sync sync = last_write_sync();
  failure_count += unit_test_report("provenance_write()", "it waits for the disk when it is told", sync == FILE_SYNCED);
  failure_count += unit_test_file_text("provenance_write(): the record is there when only its name may be lost", TEST_PATH, WHOLE_TEXT);
  return failure_count + (remove(TEST_PATH) != 0);
}

/**
 * Write to paths that lead to no file.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_wrong_paths(void) {
  struct provenance_error error = test_errors_spoil();
  const struct provenance_error missing_folder = {.status = PROVENANCE_MISSING, .system_error = ENOENT};
  enum provenance_status status = provenance_write(&test_record, "missing/" TEST_PATH, FILE_NOT_SYNCED, &error);
  size_t failure_count = test_errors_report("provenance_write()", "a folder that isn't there", status, &error, &missing_folder);

  status = provenance_write(&test_record, ".", FILE_NOT_SYNCED, &error);
  failure_count += unit_test_report("provenance_write()", "a path that leads to a folder", status == PROVENANCE_WRONG_KIND && error.status == status);

  const struct provenance_error wrong_call = {.status = PROVENANCE_BAD_ARGUMENT};
  error = test_errors_spoil();
  status = provenance_write(&test_record, NULL, FILE_NOT_SYNCED, &error);
  failure_count += test_errors_report("provenance_write()", "no path", status, &error, &wrong_call);
  error = test_errors_spoil();
  status = provenance_write(&test_record, TEST_PATH, (enum file_sync)0, &error);
  failure_count += test_errors_report("provenance_write()", "a value for the disk that is none", status, &error, &wrong_call);
  enum unit_test_find_status find_status = unit_test_find_file(TEST_PATH);
  return failure_count + unit_test_report("provenance_write()", "no file after a wrong call", find_status == UNIT_TEST_NOT_FOUND);
}

/**
 * Write a record to a stream without a buffer, on a full disk: the first write fails.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_full_stream(void) {
  FILE *stream = fopen("/dev/full", "w");
  if (stream == NULL) {
    return unit_test_report("fopen()", "a full disk", false);
  }
  size_t failure_count = (setvbuf(stream, NULL, _IONBF, 0) != 0);
  const struct provenance_error full_disk = {.status = PROVENANCE_WRITE_FAILED, .system_error = ENOSPC};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_write_text(&test_record, stream, &error);
  failure_count += test_errors_report("provenance_write_text()", "a full disk", status, &error, &full_disk);

  // The stream keeps the failure, and the number of it is gone.
  const struct provenance_error earlier_failure = {.status = PROVENANCE_WRITE_FAILED};
  errno = ENOSPC;
  error = test_errors_spoil();
  status = provenance_write_text(&test_record, stream, &error);
  failure_count += test_errors_report("provenance_write_text()", "a write that failed before", status, &error, &earlier_failure);
  status = provenance_write_text(&test_record, stream, NULL);
  failure_count += unit_test_report("provenance_write_text()", "a write that failed before, and no error", status == PROVENANCE_WRITE_FAILED);

  // A stream without a buffer keeps nothing that fclose() would have to write.
  clearerr(stream);
  return failure_count + (fclose(stream) != 0);
}

/**
 * Write a record behind a read that failed, into a stream that would take it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_earlier_failure(void) {
  FILE *stream = fopen(TEST_PATH, "w");
  if (stream == NULL) {
    return unit_test_report("fopen()", "a stream", false);
  }
  int letter = fgetc(stream); // The stream is only for writing, so this fails.
  const struct provenance_error earlier_failure = {.status = PROVENANCE_WRITE_FAILED};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_write_text(&test_record, stream, &error);
  size_t failure_count = test_errors_report("provenance_write_text()", "a read that failed before", status, &error, &earlier_failure);
  failure_count += unit_test_report("fgetc()", "a stream that is only for writing", letter == EOF);
  failure_count += (fclose(stream) != 0);
  failure_count += unit_test_file_text("provenance_write_text(): nothing is written", TEST_PATH, "");
  return failure_count + (remove(TEST_PATH) != 0);
}

/**
 * Give the call with a stream what it can't write to.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_wrong_streams(void) {
  const struct provenance_error wrong_call = {.status = PROVENANCE_BAD_ARGUMENT};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_write_text(&test_record, NULL, &error);
  size_t failure_count = test_errors_report("provenance_write_text()", "no stream", status, &error, &wrong_call);

  FILE *stream = tmpfile();
  if (stream == NULL || fwide(stream, 1) <= 0) {
    return failure_count + unit_test_report("fwide()", "a stream of wide characters", false);
  }
  error = test_errors_spoil();
  status = provenance_write_text(&test_record, stream, &error);
  failure_count += test_errors_report("provenance_write_text()", "a stream of wide characters", status, &error, &wrong_call);
  return failure_count + (fclose(stream) != 0);
}

/** {@inheritdoc} */
size_t run_write_unit_tests(void) {
  unit_test_begin_case("a record with every part");
  size_t failure_count = check_both(&test_record, WHOLE_TEXT);
  for (size_t i = 0; i < sizeof(records) / sizeof(records[0]); i++) {
    unit_test_begin_case(records[i].name);
    failure_count += check_both(&records[i].record, records[i].text);
  }
  struct provenance_record record = test_record;
  record.settings_sha256 = SETTINGS_SHA256;
  unit_test_begin_case("a record with the SHA-256 of its settings");
  failure_count += check_both(&record, WHOLE_TEXT);
  unit_test_end_case();

  failure_count += unit_test_write_text(TEST_PATH, EARLIER_TEXT);
  failure_count += test_full_disk();
  const struct provenance_error wrong_form = {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_COMMIT};
  record.commit = "a\nb";
  bool is_kept = keeps_earlier_file(&record, &wrong_form);
  failure_count += unit_test_report("provenance_write()", "a refused record leaves the earlier file", is_kept);
  enum provenance_status status = provenance_write(&test_record, TEST_PATH, FILE_NOT_SYNCED, NULL);
  failure_count += unit_test_report("provenance_write()", "no error wanted", status == PROVENANCE_OK);
  failure_count += unit_test_file_text("provenance_write(): it replaces the earlier file", TEST_PATH, WHOLE_TEXT);
  failure_count += (remove(TEST_PATH) != 0);

  failure_count += test_file_in_use();
  failure_count += test_file_answers();
  failure_count += test_wrong_paths();
  failure_count += test_wrong_streams();
  failure_count += test_full_stream();
  return failure_count + test_earlier_failure();
}
