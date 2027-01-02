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
 * @file read_file_unit_tests.c
 * @brief The tests of a file that is hashed while it is read.
 */

/**
 * For mkfifo(): plain C has no pipes.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <file_contents.h>
#include <file_options.h>
#include <file_status_codes.h>
#include <test.h>
#include <test_files.h>
#include "../include/provenance_files.h"
#include "planned_close.h"
#include "planned_seek.h"
#include "read_file_unit_tests.h"
#include "test_errors.h"
#include "test_records.h"

/**
 * The file that is read, and its text, whose SHA-256 is PRICES_SHA256.
 */
#define PRICES_PATH "prices.csv"
#define PRICES_TEXT "1;2\n"

/**
 * A file whose reading fails though it can be opened: the memory of the program has nothing at its
 * start.
 */
#define UNREADABLE_PATH "/proc/self/mem"

/**
 * What a reader does, and what it has seen.
 */
struct reader_job {

  /**
   * What it gives.
   *
   * @var enum provenance_status status.
   */
  enum provenance_status status;

  /**
   * How often it was called.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * The bytes of all calls.
   *
   * @var size_t byte_count.
   */
  size_t byte_count;
};

/**
 * A reader that does something wrong, and what the caller gets.
 */
struct wrong_reader {

  /**
   * What the reader does.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The reader.
   *
   * @var provenance_reader_function reader.
   */
  provenance_reader_function reader;

  /**
   * What the caller gets.
   *
   * @var struct provenance_error error.
   */
  struct provenance_error error;
};

/**
 * Count the bytes of a file: a provenance_reader_function.
 *
 * @param FILE *stream
 *   The file.
 * @param void *context
 *   The struct reader_job.
 *
 * @return enum provenance_status
 *   The status of the job.
 */
static enum provenance_status count_bytes(FILE *stream, void *context) {
  struct reader_job *job = context;
  job->call_count++;
  while (fgetc(stream) != EOF) {
    job->byte_count++;
  }
  return job->status;
}

/**
 * Read one byte and stop: a provenance_reader_function.
 *
 * @param FILE *stream
 *   The file.
 * @param void *context
 *   The struct reader_job.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK.
 */
static enum provenance_status read_one_byte(FILE *stream, void *context) {
  struct reader_job *job = context;
  job->call_count++;
  job->byte_count += (fgetc(stream) != EOF);
  return PROVENANCE_OK;
}

/**
 * Overlook that a stream has failed: a provenance_reader_function.
 *
 * @param FILE *stream
 *   The file.
 * @param void *context
 *   Not used.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, though nothing was read.
 */
static enum provenance_status overlook_failure(FILE *stream, void *context) {
  (void)context;
  (void)fputc('a', stream); // The stream can only be read, so this marks it as failed.
  return PROVENANCE_OK;
}

/**
 * Add a line to the file while it is read: a provenance_reader_function.
 *
 * @param FILE *stream
 *   The file.
 * @param void *context
 *   The struct reader_job.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK.
 */
static enum provenance_status add_line(FILE *stream, void *context) {
  enum file_status status = file_add_line(PRICES_PATH, "3;4", FILE_NOT_SYNCED, NULL);
  enum provenance_status read_status = count_bytes(stream, context);
  return (status == FILE_OK) ? read_status : PROVENANCE_WRITE_FAILED;
}

/**
 * Put another file at the path while the first one is read: a provenance_reader_function.
 *
 * @param FILE *stream
 *   The file.
 * @param void *context
 *   The struct reader_job.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK.
 */
static enum provenance_status replace_file(FILE *stream, void *context) {
  enum file_status status = file_put_contents(PRICES_PATH, "another file\n", FILE_NOT_SYNCED, NULL);
  enum provenance_status read_status = count_bytes(stream, context);
  return (status == FILE_OK) ? read_status : PROVENANCE_WRITE_FAILED;
}

/**
 * Let every later read of the stream fail: a provenance_reader_function.
 *
 * @param FILE *stream
 *   The file.
 * @param void *context
 *   Not used.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, or PROVENANCE_READ_FAILED when the test can't do it.
 */
static enum provenance_status break_stream(FILE *stream, void *context) {
  (void)context;
  const FILE *unreadable = freopen(UNREADABLE_PATH, "rb", stream);
  return (unreadable != NULL) ? PROVENANCE_OK : PROVENANCE_READ_FAILED;
}

/**
 * The readers.
 */
static const struct wrong_reader wrong_readers[] = {
  {"a reader that overlooks a failed read", overlook_failure, {.status = PROVENANCE_READ_FAILED}},
  {"a line that is added meanwhile", add_line, {.status = PROVENANCE_FILE_CHANGED}},
  {"a file that can't be read a second time", break_stream, {.status = PROVENANCE_READ_FAILED, .system_error = EIO}},
};

/**
 * Read a path that gives no file, and check that the list stays empty.
 *
 * @param struct provenance_files *files
 *   An empty list.
 * @param const struct provenance_request *request
 *   The request.
 * @param const struct provenance_error *expected
 *   What the call says.
 *
 * @return bool
 *   True when it says so.
 */
static bool refuses(struct provenance_files *files, const struct provenance_request *request, const struct provenance_error *expected) {
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_files_read(files, request, &error);
  size_t count = provenance_files_count(files);
  return count == 0 && test_errors_are_as(status, &error, expected);
}

/**
 * Read paths that lead to no file, and requests that are wrong.
 *
 * @param struct provenance_files *files
 *   An empty list.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_wrong_requests(struct provenance_files *files) {
  struct reader_job job = {.status = PROVENANCE_OK};
  struct provenance_request request = {.path = "missing.csv", .role = "training", .reader = count_bytes, .context = &job};
  const struct provenance_error missing = {.status = PROVENANCE_MISSING, .system_error = ENOENT};
  bool is_right = refuses(files, &request, &missing);
  size_t failure_count = unit_test_report("provenance_files_read()", "a missing file", is_right);
  const struct provenance_error folder = {.status = PROVENANCE_WRONG_KIND, .system_error = EISDIR};
  request.path = ".";
  is_right = refuses(files, &request, &folder);
  failure_count += unit_test_report("provenance_files_read()", "a folder", is_right);
  const struct provenance_error device = {.status = PROVENANCE_WRONG_KIND, .system_error = EINVAL};
  request.path = "/dev/null";
  is_right = refuses(files, &request, &device);
  failure_count += unit_test_report("provenance_files_read()", "a device", is_right);
  failure_count += (mkfifo("pipe", S_IRUSR | S_IWUSR) != 0);
  request.path = "pipe";
  is_right = refuses(files, &request, &device);
  failure_count += unit_test_report("provenance_files_read()", "a pipe without a writer", is_right);
  failure_count += (remove("pipe") != 0);
  const struct provenance_error unreadable = {.status = PROVENANCE_READ_FAILED, .system_error = EIO};
  request.path = UNREADABLE_PATH;
  is_right = refuses(files, &request, &unreadable);
  failure_count += unit_test_report("provenance_files_read()", "a file that can't be read", is_right);

  const struct provenance_error wrong_call = {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_GIVEN_FILE};
  request.path = NULL;
  is_right = refuses(files, &request, &wrong_call);
  failure_count += unit_test_report("provenance_files_read()", "no path", is_right);
  is_right = refuses(files, NULL, &wrong_call);
  failure_count += unit_test_report("provenance_files_read()", "no request", is_right);
  const struct provenance_error wrong_form = {.status = PROVENANCE_WRONG_FORM, .part = PROVENANCE_PART_GIVEN_FILE};
  request = (struct provenance_request){.path = PRICES_PATH, .role = "a (b)", .reader = count_bytes, .context = &job};
  is_right = refuses(files, &request, &wrong_form);
  failure_count += unit_test_report("provenance_files_read()", "a role with a bracket", is_right);
  return failure_count + unit_test_size("provenance_files_read(): calls of the reader for a refused path", job.call_count, 0);
}

/**
 * Read a file with readers that do something wrong.
 *
 * @param struct provenance_files *files
 *   An empty list.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_wrong_readers(struct provenance_files *files) {
  struct reader_job job = {.status = PROVENANCE_MISSING};
  struct provenance_request request = {.path = PRICES_PATH, .role = "training", .reader = count_bytes, .context = &job};
  const struct provenance_error failed = {.status = PROVENANCE_CALLBACK_FAILED};
  bool is_right = refuses(files, &request, &failed);
  size_t failure_count = unit_test_report("provenance_files_read()", "a reader that fails with a status of its own", is_right);
  job.status = PROVENANCE_OK;
  for (size_t i = 0; i < sizeof(wrong_readers) / sizeof(wrong_readers[0]); i++) {
    failure_count += unit_test_write_text(PRICES_PATH, PRICES_TEXT);
    request.reader = wrong_readers[i].reader;
    bool is_refused = refuses(files, &request, &wrong_readers[i].error);
    failure_count += unit_test_report("provenance_files_read()", wrong_readers[i].name, is_refused);
  }
  return failure_count + unit_test_write_text(PRICES_PATH, PRICES_TEXT);
}

/**
 * Let each way back to the start of the file fail once: the one before the first hash, the one
 * before the reader, and the one before the second hash.
 *
 * @param struct provenance_files *files
 *   An empty list.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_failed_seeks(struct provenance_files *files) {
  struct reader_job job = {.status = PROVENANCE_OK};
  const struct provenance_request request = {.path = PRICES_PATH, .role = "training", .reader = count_bytes, .context = &job};
  const struct provenance_error failed = {.status = PROVENANCE_READ_FAILED, .system_error = ESPIPE};
  size_t failure_count = 0;
  for (size_t i = 1; i <= 3; i++) {
    plan_failed_seek(i, ESPIPE);
    unit_test_begin_numbered_case("provenance_files_read(): no way back to the start, time", i);
    bool is_right = refuses(files, &request, &failed);
    failure_count += unit_test_bool("the number of the system", is_right, true);
  }
  unit_test_end_case();
  return failure_count + unit_test_size("provenance_files_read(): a reader gets only a file at its start", job.call_count, 1);
}

/**
 * Let the closing of the file fail, behind a reading that worked and behind one that was refused.
 * The first reason counts.
 *
 * @param struct provenance_files *files
 *   An empty list.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_failed_close(struct provenance_files *files) {
  struct reader_job job = {.status = PROVENANCE_OK};
  const struct provenance_request request = {.path = PRICES_PATH, .role = "training", .reader = count_bytes, .context = &job};
  const struct provenance_error not_closed = {.status = PROVENANCE_READ_FAILED, .system_error = EIO};
  plan_failed_close(EIO);
  bool is_right = refuses(files, &request, &not_closed);
  size_t failure_count = unit_test_report("provenance_files_read()", "a file that can't be closed", is_right);
  const struct provenance_error failed = {.status = PROVENANCE_CALLBACK_FAILED};
  job.status = PROVENANCE_MISSING;
  plan_failed_close(EIO);
  is_right = refuses(files, &request, &failed);
  return failure_count + unit_test_report("provenance_files_read()", "a reader that fails, and a file that can't be closed", is_right);
}

/**
 * Read a file in the right way, and look at the list.
 *
 * @param struct provenance_files *files
 *   An empty list.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_reading(struct provenance_files *files) {
  const struct provenance_error nothing = {.status = PROVENANCE_OK};
  struct reader_job job = {.status = PROVENANCE_OK};
  struct provenance_request request = {.path = PRICES_PATH, .role = "training", .reader = count_bytes, .context = &job};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_files_read(NULL, &request, &error);
  const struct provenance_error no_list = {.status = PROVENANCE_BAD_ARGUMENT, .part = PROVENANCE_PART_LIST};
  size_t failure_count = test_errors_report("provenance_files_read()", "no list", status, &error, &no_list);
  failure_count += unit_test_size("provenance_files_read(): calls of the reader without a list", job.call_count, 0);
  error = test_errors_spoil();
  status = provenance_files_read(NULL, NULL, &error);
  failure_count += test_errors_report("provenance_files_read()", "nothing at all", status, &error, &no_list);
  error = test_errors_spoil();
  status = provenance_files_read(files, &request, &error);
  failure_count += test_errors_report("provenance_files_read()", "a file", status, &error, &nothing);
  failure_count += unit_test_size("provenance_files_read(): the bytes that the reader gets", job.byte_count, sizeof(PRICES_TEXT) - 1);
  request.reader = read_one_byte;
  status = provenance_files_read(files, &request, NULL);
  failure_count += unit_test_report("provenance_files_read()", "a reader that stops early", status == PROVENANCE_OK);
  request.reader = NULL;
  status = provenance_files_read(files, &request, NULL);
  failure_count += unit_test_report("provenance_files_read()", "no reader", status == PROVENANCE_OK);
  failure_count += unit_test_size("provenance_files_read(): calls of the reader", job.call_count, 2);

  // Who replaces a file leaves the bytes of the opened one as they are.
  request.reader = replace_file;
  status = provenance_files_read(files, &request, NULL);
  failure_count += unit_test_report("provenance_files_read()", "a file that is replaced meanwhile", status == PROVENANCE_OK);
  request.reader = count_bytes;
  status = provenance_files_read(files, &request, NULL);
  failure_count += unit_test_report("provenance_files_read()", "the new file at the same path", status == PROVENANCE_FILE_CHANGED);

  const struct provenance_file *entries = provenance_files_entries(files);
  if (entries == NULL) {
    return failure_count + unit_test_report("provenance_files_entries()", "the file", false);
  }
  size_t number = provenance_files_count(files);
  failure_count += unit_test_size("provenance_files_count(): one path, once", number, 1);
  failure_count += unit_test_text("provenance_files_entries(): the SHA-256 of the bytes that were read", entries[0].sha256, PRICES_SHA256);
  failure_count += unit_test_text("provenance_files_entries(): the role", entries[0].role, "training");
  return failure_count + unit_test_text("provenance_files_entries(): no note", entries[0].note, "");
}

/** {@inheritdoc} */
size_t run_read_file_unit_tests(void) {
  struct provenance_files *files = provenance_files_create();
  size_t failure_count = unit_test_write_text(PRICES_PATH, PRICES_TEXT);
  failure_count += check_wrong_requests(files);
  failure_count += check_wrong_readers(files);
  failure_count += check_failed_seeks(files);
  failure_count += check_failed_close(files);
  failure_count += check_reading(files);
  provenance_files_destroy(&files);
  return failure_count + (remove(PRICES_PATH) != 0);
}
