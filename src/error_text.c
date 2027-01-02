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
 * @file error_text.c
 * @brief Write the whole sentence of an error.
 */

#include <stdbool.h>
#include <stddef.h>
#include <file_status_codes.h>
#include <str_copy.h>
#include <str_rule_exceptions.h>
#include "../include/provenance_status_codes.h"
#include "form.h"

/**
 * The room for what the system says about a number, with its closing zero byte.
 */
#define SYSTEM_WORDS_SIZE 256

/**
 * What is wrong with a line or a file of which one text is NULL. Without its array, the first one
 * is NULL itself.
 */
#define NULL_IN_ONE "is NULL, or one of its texts is"

/**
 * What a file can have that a record can't hold.
 */
#define WRONG_FILE_TEXT                                                                            \
  "has an empty path or role, a line break, a bracket in its role or at the start of a word of its " \
  "note, or a SHA-256 that is none"

/**
 * The words for an error that is about one part of a record.
 */
struct part_words {

  /**
   * The name of the part, for a text of the caller.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What follows the number of one of several, or NULL for a part of which there is one.
   *
   * @var const char *behind_number.
   */
  const char *behind_number;

  /**
   * What is wrong with it after PROVENANCE_BAD_ARGUMENT. NULL when there is nothing to say but the
   * sentence of the status.
   *
   * @var const char *null_mistake.
   */
  const char *null_mistake;

  /**
   * What is wrong with it after PROVENANCE_WRONG_FORM.
   *
   * @var const char *form_mistake.
   */
  const char *form_mistake;

  /**
   * The line of a file that should have it.
   *
   * @var const char *line.
   */
  const char *line;
};

/**
 * The words for each part. Only a file with a zero byte has a wrong form without a part.
 */
static const struct part_words words_of_parts[] = {
  [PROVENANCE_PART_NONE] = {
    .name = "the file",
    .form_mistake = "holds a zero byte, and a record is a text",
    .line = "a line",
  },
  [PROVENANCE_PART_COMMAND] = {
    .name = "text",
    .behind_number = " of the command line",
    .null_mistake = "is NULL",
    .form_mistake = "has a line break",
    .line = "the line '" NAME_COMMAND ": '",
  },
  [PROVENANCE_PART_COMMIT] = {
    .name = "the commit",
    .null_mistake = "is NULL",
    .form_mistake = "has a line break",
    .line = "the line '" NAME_COMMIT ": '",
  },
  [PROVENANCE_PART_CODE_VERSION] = {
    .name = "the version of the code",
    .null_mistake = "is NULL",
    .form_mistake = "isn't a SHA-256 of 64 hexadecimal digits in lowercase",
    .line = "the line '" NAME_CODE_VERSION ": ' with a SHA-256",
  },
  [PROVENANCE_PART_SETTINGS_SHA256] = {
    .name = "the SHA-256 of the settings",
    .form_mistake = "isn't the one of their text",
    .line = "the line '" NAME_SETTINGS_SHA256 ": ' with the SHA-256 of the settings",
  },
  [PROVENANCE_PART_LINE] = {
    .name = "line",
    .behind_number = " of the program's own",
    .null_mistake = NULL_IN_ONE,
    .form_mistake = "has a line break, or a name that is empty, has a colon or belongs to the library",
    .line = "a line 'name: value' of the program's own",
  },
  [PROVENANCE_PART_FILE] = {
    .name = "file",
    .behind_number = " of the record",
    .null_mistake = NULL_IN_ONE,
    .form_mistake = WRONG_FILE_TEXT,
    .line = "a line '" NAME_FILE VALUE_SEPARATOR "path" ROLE_START "role" ROLE_END "digits'",
  },
  [PROVENANCE_PART_SETTINGS] = {
    .name = "the text of the settings",
    .null_mistake = "is NULL, and there is a SHA-256 for it",
    .form_mistake = "doesn't have the SHA-256 that the file names: one of the two was changed, or the file was cut off",
    .line = "the line '" NAME_SETTINGS ":' in front of the settings",
  },
  [PROVENANCE_PART_GIVEN_FILE] = {
    .name = "the file of this call",
    .null_mistake = NULL_IN_ONE,
    .form_mistake = WRONG_FILE_TEXT,
    .line = "a line",
  },
  [PROVENANCE_PART_LIST] = {
    .name = "the list of files",
    .null_mistake = "is NULL: there may have been no memory for it",
    .line = "a line",
  },
};

/**
 * Find what is wrong with the part that an error is about.
 *
 * @param const struct provenance_error *error
 *   The error.
 *
 * @return const char*
 *   The words. NULL when the error says no more than its status.
 */
static const char* find_mistake(const struct provenance_error *error) {
  size_t part = (size_t)error->part;
  if (part >= sizeof(words_of_parts) / sizeof(words_of_parts[0])) {
    return NULL;
  }
  if (error->status == PROVENANCE_BAD_ARGUMENT) {
    return words_of_parts[part].null_mistake;
  }
  return (error->status == PROVENANCE_WRONG_FORM) ? words_of_parts[part].form_mistake : NULL;
}

/**
 * Write the sentence of a status, and what the system says about a read or a write that failed.
 *
 * @param const struct provenance_error *error
 *   The error.
 * @param char *text_out
 *   Receives the text. It has PROVENANCE_ERROR_TEXT_SIZE bytes.
 */
static void write_status(const struct provenance_error *error, char *text_out) {
  const char *sentence = provenance_status_text(error->status);
  bool is_refused_by_system = (error->status == PROVENANCE_READ_FAILED || error->status == PROVENANCE_WRITE_FAILED || error->status == PROVENANCE_NAME_NOT_SYNCED);
  if (!is_refused_by_system || error->system_error == 0) {
    str_copy_text_into(sentence, text_out, PROVENANCE_ERROR_TEXT_SIZE);
  } else {
    char system_words[SYSTEM_WORDS_SIZE];
    file_error_text(FILE_READ_FAILED, error->system_error, NULL, system_words, sizeof(system_words));
    str_format_text(text_out, PROVENANCE_ERROR_TEXT_SIZE, "%s The system says: %s.", sentence, system_words);
  }

  // The sentence of a status begins with a capital from A to Z. This one gets a small letter, as
  // the others here have it: a program has words of its own in front of it, such as "Error: ".
  text_out[0] = (char)(text_out[0] - 'A' + 'a');
}

/** {@inheritdoc} */
void provenance_error_text(const struct provenance_error *error, char text_out[static PROVENANCE_ERROR_TEXT_SIZE]) {
  text_out[0] = '\0';
  if (error == NULL || error->status == PROVENANCE_OK) {
    return;
  }
  const char *mistake = find_mistake(error);
  if (mistake == NULL) {
    write_status(error, text_out);
    return;
  }
  const struct part_words *words = &words_of_parts[error->part];
  if (error->line > 0) {
    str_format_text(text_out, PROVENANCE_ERROR_TEXT_SIZE, "the reading stopped at line %zu of the file: %s is missing or wrong.", error->line, words->line);
  } else if (words->behind_number != NULL) {
    str_format_text(text_out, PROVENANCE_ERROR_TEXT_SIZE, "%s %zu%s, counted from 1, %s.", words->name, error->place + 1, words->behind_number, mistake);
  } else {
    str_format_text(text_out, PROVENANCE_ERROR_TEXT_SIZE, "%s %s.", words->name, mistake);
  }
}
