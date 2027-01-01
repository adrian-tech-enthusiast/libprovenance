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
 * @file memory_unit_tests.c
 * @brief The tests of every function without memory.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator_counter.h>
#include <file_options.h>
#include <test.h>
#include <test_files.h>
#include "../include/provenance.h"
#include "memory_unit_tests.h"
#include "test_errors.h"
#include "test_records.h"

/**
 * The most requests for memory of a function, with those of the libraries under it: enough for
 * later versions of them too.
 */
#define MOST_REQUESTS 100

/**
 * What an earlier run has left at the path.
 */
#define EARLIER_TEXT "an earlier file\n"

/**
 * Say how a round has ended.
 *
 * @param enum provenance_status status
 *   What the call gave.
 * @param const struct provenance_error *error
 *   Its error.
 * @param bool is_right
 *   Whether everything else is as it has to be after this status.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_DONE, ALLOCATOR_JOB_FAILED when the memory was missing and the error says so, or
 *   ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result name_result(enum provenance_status status, const struct provenance_error *error, bool is_right) {
  const struct provenance_error no_memory = {.status = PROVENANCE_NO_MEMORY};
  if (!is_right) {
    return ALLOCATOR_JOB_WRONG;
  }
  if (status == PROVENANCE_OK) {
    return ALLOCATOR_JOB_DONE;
  }
  return test_errors_are_as(status, error, &no_memory) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Write a record over an earlier file: an allocator_job_function.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_WRONG also when the earlier file is gone without a new one.
 */
static enum allocator_job_result write_record(void *context) {
  (void)context;
  size_t wrong_count = unit_test_write_text(TEST_PATH, EARLIER_TEXT);
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_write(&test_record, TEST_PATH, FILE_NOT_SYNCED, &error);
  bool is_written = unit_test_has_file_bytes(TEST_PATH, WHOLE_TEXT, sizeof(WHOLE_TEXT) - 1);
  bool is_kept = unit_test_has_file_bytes(TEST_PATH, EARLIER_TEXT, sizeof(EARLIER_TEXT) - 1);
  bool is_right = (status == PROVENANCE_OK) ? is_written : is_kept;
  return name_result(status, &error, is_right && wrong_count == 0);
}

/**
 * Read a record: an allocator_job_function.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_WRONG also when a refusal gives a reading.
 */
static enum allocator_job_result read_record(void *context) {
  (void)context;
  struct provenance_error error = test_errors_spoil();

  // The call has to take away what stood there before.
  void *earlier_value = &error;
  struct provenance_reading *reading = earlier_value;
  enum provenance_status status = provenance_read(TEST_PATH, PROVENANCE_NO_LIMIT, &reading, &error);
  bool is_read = (status == PROVENANCE_OK);
  bool is_right = (is_read == (reading != NULL));
  if (reading != NULL) {
    const struct provenance_record *record = provenance_reading_record(reading);
    is_right = is_right && test_records_are_same(record, &test_record);
  }
  provenance_reading_destroy(&reading);
  return name_result(status, &error, is_right);
}

/**
 * Read a file into a new list: an allocator_job_function.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_WRONG also when a refused file is in the list.
 */
static enum allocator_job_result read_file(void *context) {
  (void)context;
  struct provenance_files *files = provenance_files_create();
  if (files == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  const struct provenance_request request = {.path = TEST_PATH, .role = "a role"};
  struct provenance_error error = test_errors_spoil();
  enum provenance_status status = provenance_files_read(files, &request, &error);
  size_t count = provenance_files_count(files);
  bool is_read = (status == PROVENANCE_OK);
  bool is_right = (is_read == (count == 1));
  provenance_files_destroy(&files);
  return name_result(status, &error, is_right);
}

/** {@inheritdoc} */
size_t run_memory_unit_tests(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job writing = {.run = write_record, .most_rounds = MOST_REQUESTS};
  struct allocator_counter_result result = allocator_counter_fail_both_ways(counter, &writing);
  size_t failure_count = unit_test_report("provenance_write()", result.text, result.is_right);

  // The last round of the first job has written the record.
  const struct allocator_counter_job reading = {.run = read_record, .most_rounds = MOST_REQUESTS};
  result = allocator_counter_fail_both_ways(counter, &reading);
  failure_count += unit_test_report("provenance_read()", result.text, result.is_right);
  const struct allocator_counter_job listing = {.run = read_file, .most_rounds = MOST_REQUESTS};
  result = allocator_counter_fail_both_ways(counter, &listing);
  failure_count += unit_test_report("provenance_files_read()", result.text, result.is_right);
  return failure_count + (remove(TEST_PATH) != 0);
}
