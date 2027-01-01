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
 * @file random_unit_tests.c
 * @brief The tests of random records, written and read again.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <file_contents.h>
#include <file_options.h>
#include <file_status_codes.h>
#include <prng.h>
#include <test.h>
#include <test_files.h>
#include "../include/provenance_record.h"
#include "random_unit_tests.h"
#include "test_records.h"

/**
 * How many records are written, the most things of each kind in one, and the most pieces of a text.
 */
#define ROUND_COUNT 3000
#define MOST_ENTRIES 4
#define MOST_PIECES 6

/**
 * The room for a text: each piece has at most 10 bytes.
 */
#define TEXT_SIZE 80

/**
 * What the texts are made of. The first ones may stand in every text, the next one not in a role or
 * a note, the one behind it not in a name, and the last ones only in the settings.
 */
static const char *const pieces[] = {"a", "config", "input", "sha256 ", " ", "  ", "\t", "1", "-dirty", "\xC3\xA9", "\xFF", ")", " (", "(", ":", ": ", "\n", "\r\n", "config:\n"};

/**
 * How many pieces each kind of text may have, counted from the first one.
 */
#define ROLE_PIECES 11
#define NAME_PIECES 14
#define LINE_PIECES 16
#define ALL_PIECES 19

/**
 * A random record, with the room for its texts.
 */
struct random_record {

  /**
   * The record. Its lists are the ones below.
   *
   * @var struct provenance_record record.
   */
  struct provenance_record record;

  /**
   * The arguments.
   *
   * @var const char *arguments[MOST_ENTRIES].
   */
  const char *arguments[MOST_ENTRIES];

  /**
   * Their texts.
   *
   * @var char argument_texts[MOST_ENTRIES][TEXT_SIZE].
   */
  char argument_texts[MOST_ENTRIES][TEXT_SIZE];

  /**
   * The lines.
   *
   * @var struct provenance_line lines[MOST_ENTRIES].
   */
  struct provenance_line lines[MOST_ENTRIES];

  /**
   * Their names and values.
   *
   * @var char line_texts[MOST_ENTRIES][2][TEXT_SIZE].
   */
  char line_texts[MOST_ENTRIES][2][TEXT_SIZE];

  /**
   * The files.
   *
   * @var struct provenance_file files[MOST_ENTRIES].
   */
  struct provenance_file files[MOST_ENTRIES];

  /**
   * Their paths, roles and notes.
   *
   * @var char file_texts[MOST_ENTRIES][3][TEXT_SIZE].
   */
  char file_texts[MOST_ENTRIES][3][TEXT_SIZE];

  /**
   * The commit.
   *
   * @var char commit[TEXT_SIZE].
   */
  char commit[TEXT_SIZE];

  /**
   * The settings.
   *
   * @var char settings[TEXT_SIZE].
   */
  char settings[TEXT_SIZE];
};

/**
 * Draw a text.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const char *beginning
 *   What it begins with. The empty text for nothing.
 * @param char text_out[TEXT_SIZE]
 *   Receives the text.
 * @param size_t piece_kinds
 *   How many of the pieces it may have.
 *
 * @return const char*
 *   The text.
 */
static const char* draw_text(struct prng *prng, const char *beginning, char text_out[TEXT_SIZE], size_t piece_kinds) {
  size_t length = strlen(beginning);
  memcpy(text_out, beginning, length + 1);
  uint64_t piece_count = prng_next_below(prng, MOST_PIECES + 1);
  for (uint64_t i = 0; i < piece_count; i++) {
    uint64_t kind = prng_next_below(prng, piece_kinds);
    size_t piece_length = strlen(pieces[kind]);
    memcpy(&text_out[length], pieces[kind], piece_length + 1);
    length += piece_length;
  }
  return text_out;
}

/**
 * Draw the arguments, the lines and the files of a record.
 *
 * @param struct prng *prng
 *   The generator.
 * @param struct random_record *random_out
 *   Receives them.
 */
static void draw_lists(struct prng *prng, struct random_record *random_out) {
  struct provenance_record *record = &random_out->record;
  record->argument_count = (size_t)prng_next_below(prng, MOST_ENTRIES + 1);
  for (size_t i = 0; i < record->argument_count; i++) {
    random_out->arguments[i] = draw_text(prng, "", random_out->argument_texts[i], LINE_PIECES);
  }
  record->line_count = (size_t)prng_next_below(prng, MOST_ENTRIES + 1);
  for (size_t i = 0; i < record->line_count; i++) {
    random_out->lines[i].name = draw_text(prng, "b", random_out->line_texts[i][0], NAME_PIECES);
    random_out->lines[i].value = draw_text(prng, "", random_out->line_texts[i][1], LINE_PIECES);
  }
  record->file_count = (size_t)prng_next_below(prng, MOST_ENTRIES + 1);
  for (size_t i = 0; i < record->file_count; i++) {
    struct provenance_file *file = &random_out->files[i];
    bool begins_with_bracket = (prng_next_below(prng, 2) == 0);
    file->path = draw_text(prng, begins_with_bracket ? " (" : "b", random_out->file_texts[i][0], LINE_PIECES);
    file->role = draw_text(prng, "b", random_out->file_texts[i][1], ROLE_PIECES);
    file->sha256 = (i % 2 == 0) ? MODEL_SHA256 : PRICES_SHA256;
    file->note = draw_text(prng, "", random_out->file_texts[i][2], ROLE_PIECES);
  }
  record->arguments = random_out->arguments;
  record->lines = random_out->lines;
  record->files = random_out->files;
}

/**
 * Write a record, read it, and write what was read.
 *
 * @param const struct provenance_record *record
 *   The record.
 *
 * @return bool
 *   True when it gives the same facts, and the same file again.
 */
static bool comes_back(const struct provenance_record *record) {
  enum provenance_status status = provenance_write(record, TEST_PATH, FILE_NOT_SYNCED, NULL);
  struct provenance_reading *reading = NULL;
  if (status == PROVENANCE_OK) {
    status = provenance_read(TEST_PATH, PROVENANCE_NO_LIMIT, &reading, NULL);
  }
  if (status != PROVENANCE_OK) {
    return false;
  }
  const struct provenance_record *read_record = provenance_reading_record(reading);
  bool is_same = test_records_are_same(record, read_record);
  status = provenance_write(read_record, "again.txt", FILE_NOT_SYNCED, NULL);
  provenance_reading_destroy(&reading);
  char *bytes = NULL;
  size_t length = 0;
  enum file_status file_status = file_read(TEST_PATH, FILE_NO_LIMIT, &bytes, &length, NULL);
  bool is_written = (status == PROVENANCE_OK && file_status == FILE_OK);
  bool is_same_file = is_written && unit_test_has_file_bytes("again.txt", bytes, length);
  allocator_free(bytes);
  return is_same && is_same_file;
}

/** {@inheritdoc} */
size_t run_random_unit_tests(void) {
  struct prng prng = prng_start(11);
  static struct random_record random_record;
  size_t lost_count = 0;
  for (size_t i = 0; i < ROUND_COUNT; i++) {
    random_record.record = (struct provenance_record){.code_version = CODE_VERSION};
    draw_lists(&prng, &random_record);
    random_record.record.commit = draw_text(&prng, "", random_record.commit, LINE_PIECES);
    bool has_settings = (prng_next_below(&prng, 4) > 0);
    random_record.record.settings = has_settings ? draw_text(&prng, "", random_record.settings, ALL_PIECES) : NULL;
    lost_count += !comes_back(&random_record.record);
  }
  size_t failure_count = unit_test_size("provenance_read(): random records that don't come back", lost_count, 0);
  failure_count += (remove(TEST_PATH) != 0);
  return failure_count + (remove("again.txt") != 0);
}
