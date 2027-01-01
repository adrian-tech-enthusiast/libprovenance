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
 * @file test_records.c
 * @brief A record that uses every part, and the comparison of two records.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "test_records.h"

/**
 * The room for a command: more than any test needs.
 */
#define COMMAND_SIZE 4096

/**
 * The arguments of the record. The last one has a space, so its file can't tell how many there are.
 */
static const char *const test_arguments[] = {"./model", "train", "--data", "prices (new).csv"};

/**
 * Its two lines.
 */
static const struct provenance_line test_lines[] = {
  {.name = "seed", .value = "7"},
  {.name = "taken from", .value = "https://example.com/a: b (c)"},
};

/**
 * Its two files.
 */
static const struct provenance_file test_files[] = {
  {.path = "prices (new).csv", .role = "training", .sha256 = PRICES_SHA256, .note = "last id 7"},
  {.path = "model.json", .role = "start", .sha256 = MODEL_SHA256},
};

/** {@inheritdoc} */
const struct provenance_record test_record = {
  .arguments = test_arguments,
  .argument_count = 4,
  .commit = "3f2a91c0+v1.2.0",
  .code_version = CODE_VERSION,
  .lines = test_lines,
  .line_count = 2,
  .files = test_files,
  .file_count = 2,
  .settings = SETTINGS,
};

/**
 * Write the arguments of a record with one space between them.
 *
 * @param const struct provenance_record *record
 *   The record.
 * @param char command_out[COMMAND_SIZE]
 *   Receives the text.
 *
 * @return bool
 *   True when there was room for all of it.
 */
static bool join_command(const struct provenance_record *record, char command_out[COMMAND_SIZE]) {
  size_t length = 0;
  command_out[0] = '\0';
  for (size_t i = 0; i < record->argument_count; i++) {
    const char *separator = (i == 0) ? "" : " ";
    int added = snprintf(&command_out[length], COMMAND_SIZE - length, "%s%s", separator, record->arguments[i]);
    if (added < 0 || (size_t)added >= COMMAND_SIZE - length) {
      return false;
    }
    length += (size_t)added;
  }
  return true;
}

/**
 * Compare two texts of which each may be NULL.
 *
 * @param const char *first
 *   One text.
 * @param const char *second
 *   The other one.
 *
 * @return bool
 *   True when both have the same bytes, or both are NULL.
 */
static bool are_same_texts(const char *first, const char *second) {
  if (first == NULL || second == NULL) {
    return first == second;
  }
  return strcmp(first, second) == 0;
}

/**
 * Compare the lines of two records.
 *
 * @param const struct provenance_record *first
 *   One record.
 * @param const struct provenance_record *second
 *   The other one.
 *
 * @return bool
 *   True when they have the same ones in the same order.
 */
static bool have_same_lines(const struct provenance_record *first, const struct provenance_record *second) {
  if (first->line_count != second->line_count) {
    return false;
  }
  for (size_t i = 0; i < first->line_count; i++) {
    bool is_same_name = are_same_texts(first->lines[i].name, second->lines[i].name);
    if (!is_same_name || !are_same_texts(first->lines[i].value, second->lines[i].value)) {
      return false;
    }
  }
  return true;
}

/**
 * Compare two files.
 *
 * @param const struct provenance_file *first
 *   One file.
 * @param const struct provenance_file *second
 *   The other one.
 *
 * @return bool
 *   True when all four texts are the same.
 */
static bool are_same_files(const struct provenance_file *first, const struct provenance_file *second) {
  const char *first_note = (first->note != NULL) ? first->note : "";
  const char *second_note = (second->note != NULL) ? second->note : "";
  bool is_same_place = are_same_texts(first->path, second->path) && are_same_texts(first->role, second->role);
  return is_same_place && are_same_texts(first->sha256, second->sha256) && are_same_texts(first_note, second_note);
}

/** {@inheritdoc} */
bool test_records_are_same(const struct provenance_record *first, const struct provenance_record *second) {
  char first_command[COMMAND_SIZE];
  char second_command[COMMAND_SIZE];
  bool has_room = join_command(first, first_command) && join_command(second, second_command);
  if (!has_room || !are_same_texts(first_command, second_command)) {
    return false;
  }
  bool is_same_build = are_same_texts(first->commit, second->commit) && are_same_texts(first->code_version, second->code_version);
  if (!is_same_build || !are_same_texts(first->settings, second->settings)) {
    return false;
  }
  if (first->file_count != second->file_count) {
    return false;
  }
  for (size_t i = 0; i < first->file_count; i++) {
    if (!are_same_files(&first->files[i], &second->files[i])) {
      return false;
    }
  }
  return have_same_lines(first, second);
}
