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
 * @file files_unit_tests.c
 * @brief The tests of the list of files.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <test.h>
#include "../include/provenance_files.h"
#include "files_unit_tests.h"
#include "planned_hash.h"
#include "test_errors.h"
#include "test_records.h"

/**
 * How many files a long list gets: more than its first room.
 */
#define MANY_FILES 100

/**
 * The size of a path with a number.
 */
#define PATH_SIZE 8

/**
 * A file that no list takes.
 */
struct refused_file {

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The file.
   *
   * @var struct provenance_file file.
   */
  struct provenance_file file;

  /**
   * The answer.
   *
   * @var enum provenance_status status.
   */
  enum provenance_status status;
};

/**
 * The files.
 */
static const struct refused_file refused_files[] = {
  {"no path", {.role = "a", .sha256 = MODEL_SHA256}, PROVENANCE_BAD_ARGUMENT},
  {"no role", {.path = "a", .sha256 = MODEL_SHA256}, PROVENANCE_BAD_ARGUMENT},
  {"no SHA-256", {.path = "a", .role = "a"}, PROVENANCE_BAD_ARGUMENT},
  {"a path with a line break", {.path = "a\n", .role = "a", .sha256 = MODEL_SHA256}, PROVENANCE_WRONG_FORM},
  {"a role with a bracket", {.path = "a", .role = "(a", .sha256 = MODEL_SHA256}, PROVENANCE_WRONG_FORM},
  {"a SHA-256 that is none", {.path = "a", .role = "a", .sha256 = "1"}, PROVENANCE_WRONG_FORM},
  {"a note that looks like a role", {.path = "a", .role = "a", .sha256 = MODEL_SHA256, .note = "a (b)"}, PROVENANCE_WRONG_FORM},
};

/**
 * Compare a file of a list with four texts.
 *
 * @param const struct provenance_file *file
 *   The file.
 * @param const struct provenance_file *expected
 *   The texts.
 *
 * @return bool
 *   True when all are the same.
 */
static bool has_texts(const struct provenance_file *file, const struct provenance_file *expected) {
  bool is_same_place = strcmp(file->path, expected->path) == 0 && strcmp(file->role, expected->role) == 0;
  return is_same_place && strcmp(file->sha256, expected->sha256) == 0 && strcmp(file->note, expected->note) == 0;
}

/**
 * Add the files that a list refuses, or that it has already.
 *
 * @param struct provenance_files *files
 *   A list with one file: "a", "first", MODEL_SHA256, "last id 7".
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_second_adds(struct provenance_files *files) {
  const struct provenance_error nothing = {.status = PROVENANCE_OK};
  const struct provenance_file same = {.path = "a", .role = "second", .sha256 = MODEL_SHA256, .note = "b"};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_files_add(files, &same, &error);
  size_t failure_count = test_errors_report("provenance_files_add()", "the same file again is no mistake", status, &error, &nothing);

  const struct provenance_error no_list = {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_LIST};
  const struct provenance_error changed = {.status = PROVENANCE_FILE_CHANGED};
  const struct provenance_file other = {.path = "a", .role = "first", .sha256 = PRICES_SHA256};
  error = test_errors_spoil();
  status = provenance_files_add(files, &other, &error);
  failure_count += test_errors_report("provenance_files_add()", "the same path with other contents", status, &error, &changed);
  for (size_t i = 0; i < sizeof(refused_files) / sizeof(refused_files[0]); i++) {
    const struct provenance_error expected = {.status = refused_files[i].status, .part = PROVENANCE_PART_GIVEN_FILE};
    unit_test_begin_case(refused_files[i].name);
    error = test_errors_spoil();
    status = provenance_files_add(files, &refused_files[i].file, &error);
    failure_count += test_errors_report("provenance_files_add()", "the reason", status, &error, &expected);
    error = test_errors_spoil();
    status = provenance_files_add(NULL, &refused_files[i].file, &error);
    failure_count += test_errors_report("provenance_files_add()", "no list comes before it", status, &error, &no_list);
  }
  unit_test_end_case();
  error = test_errors_spoil();
  status = provenance_files_add(NULL, &same, &error);
  failure_count += test_errors_report("provenance_files_add()", "a right file, and no list", status, &error, &no_list);
  const struct provenance_error wrong_call = {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_GIVEN_FILE};
  error = test_errors_spoil();
  status = provenance_files_add(files, NULL, &error);
  return failure_count + test_errors_report("provenance_files_add()", "no file", status, &error, &wrong_call);
}

/**
 * Add files to a list, and look at it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_adding(void) {
  struct provenance_files *files = provenance_files_create();
  size_t number = provenance_files_count(files);
  size_t failure_count = unit_test_size("provenance_files_count(): an empty list", number, 0);
  const void *pointer = provenance_files_entries(files);
  failure_count += unit_test_null("provenance_files_entries(): an empty list", pointer);

  // The texts are copied, so the caller may change its own.
  char path[] = "a";
  const struct provenance_file file = {.path = path, .role = "first", .sha256 = MODEL_SHA256, .note = "last id 7"};
  enum provenance_status status = provenance_files_add(files, &file, NULL);
  failure_count += unit_test_report("provenance_files_add()", "a file, and no error wanted", status == PROVENANCE_OK);
  path[0] = 'b';
  failure_count += check_second_adds(files);
  const struct provenance_file expected = {.path = "a", .role = "first", .sha256 = MODEL_SHA256, .note = "last id 7"};
  const struct provenance_file *entries = provenance_files_entries(files);
  bool has_one = (provenance_files_count(files) == 1 && entries != NULL);
  bool is_right = has_one && has_texts(&entries[0], &expected);
  failure_count += unit_test_report("provenance_files_entries()", "the list has what came first", is_right);

  provenance_files_destroy(&files);
  failure_count += unit_test_null("provenance_files_destroy(): the pointer", files);
  provenance_files_destroy(&files);
  provenance_files_destroy(NULL);
  number = provenance_files_count(NULL);
  failure_count += unit_test_size("provenance_files_count(): no list", number, 0);
  pointer = provenance_files_entries(NULL);
  return failure_count + unit_test_null("provenance_files_entries(): no list", pointer);
}

/**
 * Add a file by its text.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_adding_texts(void) {
  struct provenance_files *files = provenance_files_create();
  const struct provenance_file file = {.path = "model.json", .role = "start", .sha256 = "not read", .note = "b"};
  const struct provenance_error nothing = {.status = PROVENANCE_OK};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_files_add_text(files, &file, "{}\n", &error);
  size_t failure_count = test_errors_report("provenance_files_add_text()", "a text", status, &error, &nothing);
  const struct provenance_file expected = {.path = "model.json", .role = "start", .sha256 = MODEL_SHA256, .note = "b"};
  const struct provenance_file *entries = provenance_files_entries(files);
  bool is_right = entries != NULL && has_texts(&entries[0], &expected);
  failure_count += unit_test_report("provenance_files_add_text()", "the SHA-256 of the text", is_right);

  const struct provenance_error changed = {.status = PROVENANCE_FILE_CHANGED};
  error = test_errors_spoil();
  status = provenance_files_add_text(files, &file, "{ }\n", &error);
  failure_count += test_errors_report("provenance_files_add_text()", "another text", status, &error, &changed);
  const struct provenance_error wrong_call = {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_GIVEN_FILE};
  error = test_errors_spoil();
  status = provenance_files_add_text(files, &file, NULL, &error);
  failure_count += test_errors_report("provenance_files_add_text()", "no text", status, &error, &wrong_call);
  error = test_errors_spoil();
  status = provenance_files_add_text(files, NULL, "{}\n", &error);
  failure_count += test_errors_report("provenance_files_add_text()", "no file", status, &error, &wrong_call);
  const struct provenance_error too_large = {.status = PROVENANCE_TOO_LARGE, .part = PROVENANCE_PART_GIVEN_FILE};
  plan_refused_hash();
  error = test_errors_spoil();
  status = provenance_files_add_text(files, &file, "{}\n", &error);
  failure_count += test_errors_report("provenance_files_add_text()", "a text that is too long for a SHA-256", status, &error, &too_large);
  error = test_errors_spoil();
  status = provenance_files_add_text(NULL, &file, "{}\n", &error);
  const struct provenance_error no_list = {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_LIST};
  failure_count += test_errors_report("provenance_files_add_text()", "no list", status, &error, &no_list);
  error = test_errors_spoil();
  status = provenance_files_add_text(NULL, NULL, NULL, &error);
  failure_count += test_errors_report("provenance_files_add_text()", "nothing at all", status, &error, &no_list);
  provenance_files_destroy(&files);
  return failure_count;
}

/**
 * Add so many files that the list moves, and look at the first ones afterwards.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t test_long_list(void) {
  struct provenance_files *files = provenance_files_create();
  size_t wrong_count = 0;
  for (size_t i = 0; i < MANY_FILES; i++) {
    char path[PATH_SIZE] = {'f', (char)('0' + (i / 10)), (char)('0' + (i % 10)), '\0'};
    const struct provenance_file file = {.path = path, .role = "a role", .sha256 = (i % 2 == 0) ? MODEL_SHA256 : PRICES_SHA256};
    enum provenance_status status = provenance_files_add(files, &file, NULL);
    wrong_count += (status != PROVENANCE_OK);
  }
  const struct provenance_file *entries = provenance_files_entries(files);
  size_t count = provenance_files_count(files);
  size_t failure_count = unit_test_size("provenance_files_add(): many files", count, MANY_FILES);
  for (size_t i = 0; i < count; i++) {
    const char path[PATH_SIZE] = {'f', (char)('0' + (i / 10)), (char)('0' + (i % 10)), '\0'};
    const struct provenance_file expected = {.path = path, .role = "a role", .sha256 = (i % 2 == 0) ? MODEL_SHA256 : PRICES_SHA256, .note = ""};
    wrong_count += !has_texts(&entries[i], &expected);
  }
  failure_count += unit_test_size("provenance_files_entries(): files that have changed", wrong_count, 0);

  // The list goes into a record as it is.
  const struct provenance_record record = {.commit = "", .code_version = CODE_VERSION, .files = entries, .file_count = count};
  enum provenance_status status = provenance_check_record(&record, NULL);
  failure_count += unit_test_report("provenance_check_record()", "a record with the files of a list", status == PROVENANCE_OK);
  provenance_files_destroy(&files);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_files_unit_tests(void) {
  size_t failure_count = test_adding();
  failure_count += test_adding_texts();
  return failure_count + test_long_list();
}
