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
 * @file read.c
 * @brief Read a record: take its text apart line by line, in the place where it stands.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <file_contents.h>
#include <sha256.h>
#include <str_question.h>
#include <str_reader.h>
#include "check.h"
#include "error.h"
#include "form.h"
#include "reading.h"

/**
 * A text that is taken apart.
 */
struct record_reader {

  /**
   * Where the record goes.
   *
   * @var struct provenance_reading *reading.
   */
  struct provenance_reading *reading;

  /**
   * What is left of the text.
   *
   * @var char *rest.
   */
  char *rest;

  /**
   * The line that was taken last, counted from 1.
   *
   * @var size_t line.
   */
  size_t line;

  /**
   * The error of the caller, or NULL.
   *
   * @var struct provenance_error *error.
   */
  struct provenance_error *error;
};

/**
 * Take the next line.
 *
 * @param struct record_reader *reader
 *   The reader.
 *
 * @return char*
 *   The line. NULL when the text ends, or its last line has no end.
 */
static char* take_line(struct record_reader *reader) {
  reader->line++;
  return str_take_line(&reader->rest);
}

/**
 * Take the value of the next line, which has to have a name.
 *
 * @param struct record_reader *reader
 *   The reader.
 * @param const char *name
 *   The name.
 *
 * @return const char*
 *   The value. NULL when the line is missing, or is another one.
 */
static const char* take_value(struct record_reader *reader, const char *name) {
  const char *line = take_line(reader);
  const char *behind_name = str_text_after(line, name);
  return str_text_after(behind_name, VALUE_SEPARATOR);
}

/**
 * Refuse the line that was taken last.
 *
 * @param const struct record_reader *reader
 *   The reader.
 * @param enum provenance_part part
 *   The part that it should have.
 * @param size_t place
 *   Which one of several.
 *
 * @return enum provenance_status
 *   PROVENANCE_WRONG_FORM.
 */
static enum provenance_status refuse_line(const struct record_reader *reader, enum provenance_part part, size_t place) {
  return provenance_internal_report(reader->error, (struct provenance_error){.status = PROVENANCE_WRONG_FORM, .part = part, .place = place, .line = reader->line});
}

/**
 * Read the command line.
 *
 * @param struct record_reader *reader
 *   The reader, at the start of the text.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK or PROVENANCE_WRONG_FORM.
 */
static enum provenance_status read_command(struct record_reader *reader) {
  const char *line = take_line(reader);
  const char *arguments = str_text_after(line, NAME_COMMAND ":");
  if (provenance_internal_check_text(arguments) != PROVENANCE_OK) {
    return refuse_line(reader, PROVENANCE_PART_COMMAND, 0);
  }
  if (arguments[0] == '\0') {
    return PROVENANCE_OK;
  }
  if (arguments[0] != ' ') {
    return refuse_line(reader, PROVENANCE_PART_COMMAND, 0);
  }
  struct provenance_reading *reading = reader->reading;
  reading->command = &arguments[1];
  reading->record.arguments = &reading->command;
  reading->record.argument_count = 1;
  return PROVENANCE_OK;
}

/**
 * Read what the program was built from.
 *
 * @param struct record_reader *reader
 *   The reader, behind the command line.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK or PROVENANCE_WRONG_FORM.
 */
static enum provenance_status read_build(struct record_reader *reader) {
  struct provenance_record *record = &reader->reading->record;
  record->commit = take_value(reader, NAME_COMMIT);
  if (provenance_internal_check_text(record->commit) != PROVENANCE_OK) {
    return refuse_line(reader, PROVENANCE_PART_COMMIT, 0);
  }
  record->code_version = take_value(reader, NAME_CODE_VERSION);
  if (provenance_internal_check_sha256(record->code_version) != PROVENANCE_OK) {
    return refuse_line(reader, PROVENANCE_PART_CODE_VERSION, 0);
  }
  return PROVENANCE_OK;
}

/**
 * Read the SHA-256 of the settings, when the record has one.
 *
 * @param struct record_reader *reader
 *   The reader, behind the version of the code.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, also without such a line, or PROVENANCE_WRONG_FORM.
 */
static enum provenance_status read_settings_sha256(struct record_reader *reader) {
  if (str_text_after(reader->rest, NAME_SETTINGS_SHA256 ":") == NULL) {
    return PROVENANCE_OK;
  }
  const char *digits = take_value(reader, NAME_SETTINGS_SHA256);
  if (provenance_internal_check_sha256(digits) != PROVENANCE_OK) {
    return refuse_line(reader, PROVENANCE_PART_SETTINGS_SHA256, 0);
  }
  reader->reading->record.settings_sha256 = digits;
  return PROVENANCE_OK;
}

/**
 * Read a line of the program's own.
 *
 * @param struct record_reader *reader
 *   The reader.
 * @param char *line
 *   The line, or NULL when it has no end.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM or PROVENANCE_NO_MEMORY.
 */
static enum provenance_status read_own_line(struct record_reader *reader, char *line) {
  struct provenance_record *record = &reader->reading->record;
  char *colon = (line != NULL) ? strchr(line, ':') : NULL;
  if (colon == NULL || colon[1] != ' ') {
    return refuse_line(reader, PROVENANCE_PART_LINE, record->line_count);
  }
  colon[0] = '\0';
  const struct provenance_line own_line = {.name = line, .value = &colon[2]};
  if (provenance_internal_check_line(&own_line) != PROVENANCE_OK) {
    return refuse_line(reader, PROVENANCE_PART_LINE, record->line_count);
  }
  struct provenance_line *place = allocator_list_add(&reader->reading->lines);
  if (place == NULL) {
    return provenance_internal_report(reader->error, (struct provenance_error){.status = PROVENANCE_NO_MEMORY});
  }
  *place = own_line;
  record->lines = reader->reading->lines.items;
  record->line_count++;
  return PROVENANCE_OK;
}

/**
 * Find where the role of a file begins. The path can hold brackets too, so the last one counts.
 *
 * @param char *text
 *   The value of the line.
 *
 * @return char*
 *   The last ROLE_START of the text. NULL when there is none.
 */
static char* find_role(char *text) {
  char *last = NULL;
  for (char *found = strstr(text, ROLE_START); found != NULL; found = strstr(&found[1], ROLE_START)) {
    last = found;
  }
  return last;
}

/**
 * Take the line of a file apart: "path (role) sha256 digits note".
 *
 * @param char *text
 *   The value of the line. It gets a zero byte behind each part.
 * @param struct provenance_file *file_out
 *   Receives the parts, which point into the text. Their form isn't checked.
 *
 * @return bool
 *   True when the line has every part; otherwise false.
 */
static bool split_file(char *text, struct provenance_file *file_out) {
  char *role = find_role(text);
  char *role_end = (role != NULL) ? strstr(role, ROLE_END) : NULL;
  if (role_end == NULL) {
    return false;
  }
  char *digits = &role_end[strlen(ROLE_END)];
  char *digits_end = &digits[strcspn(digits, " ")];
  bool has_note = (digits_end[0] == ' ');
  if (has_note && digits_end[1] == '\0') {
    return false; // Without a note, no space is written.
  }
  *file_out = (struct provenance_file){.path = text, .role = &role[strlen(ROLE_START)], .sha256 = digits};
  file_out->note = has_note ? &digits_end[1] : digits_end;
  role[0] = '\0';
  role_end[0] = '\0';
  digits_end[0] = '\0';
  return true;
}

/**
 * Read the line of a file.
 *
 * @param struct record_reader *reader
 *   The reader.
 * @param char *line
 *   The line, which begins with the name of such a line.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM or PROVENANCE_NO_MEMORY.
 */
static enum provenance_status read_file(struct record_reader *reader, char *line) {
  struct provenance_record *record = &reader->reading->record;
  struct provenance_file file = {.path = NULL};
  size_t name_length = strlen(NAME_FILE VALUE_SEPARATOR);
  bool has_value = (str_text_after(line, NAME_FILE VALUE_SEPARATOR) != NULL);
  bool is_whole = has_value && split_file(&line[name_length], &file);
  if (!is_whole || provenance_internal_check_file(&file) != PROVENANCE_OK) {
    return refuse_line(reader, PROVENANCE_PART_FILE, record->file_count);
  }
  struct provenance_file *place = allocator_list_add(&reader->reading->files);
  if (place == NULL) {
    return provenance_internal_report(reader->error, (struct provenance_error){.status = PROVENANCE_NO_MEMORY});
  }
  *place = file;
  record->files = reader->reading->files.items;
  record->file_count++;
  return PROVENANCE_OK;
}

/**
 * Read the settings, which are the rest of the text.
 *
 * @param struct record_reader *reader
 *   The reader, behind the line.
 * @param const char *line
 *   The line in front of the settings, which begins with their name and a colon.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, or PROVENANCE_WRONG_FORM when something stands behind the colon, or the
 *   settings don't have the SHA-256 of the record. PROVENANCE_TOO_LARGE for more bytes than a
 *   SHA-256 takes.
 */
static enum provenance_status read_settings(struct record_reader *reader, const char *line) {
  struct provenance_record *record = &reader->reading->record;
  if (strcmp(line, NAME_SETTINGS ":") != 0) {
    return refuse_line(reader, PROVENANCE_PART_SETTINGS, 0);
  }
  if (record->settings_sha256 == NULL) {
    return refuse_line(reader, PROVENANCE_PART_SETTINGS_SHA256, 0);
  }
  char sha256[SHA256_HEX_SIZE];
  enum provenance_status status = provenance_internal_hash_text(reader->rest, sha256);
  if (status == PROVENANCE_OK && strcmp(sha256, record->settings_sha256) != 0) {
    status = PROVENANCE_WRONG_FORM;
  }
  if (status != PROVENANCE_OK) {
    return provenance_internal_report(reader->error, (struct provenance_error){.status = status, .part = PROVENANCE_PART_SETTINGS});
  }
  record->settings = reader->rest;
  return PROVENANCE_OK;
}

/**
 * Read a line between the head of a record and its settings.
 *
 * @param struct record_reader *reader
 *   The reader.
 * @param char *line
 *   The line, or NULL when it has no end.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM or PROVENANCE_NO_MEMORY.
 */
static enum provenance_status read_fact(struct record_reader *reader, char *line) {
  const struct provenance_record *record = &reader->reading->record;
  if (str_text_after(line, NAME_FILE ":") != NULL) {
    return read_file(reader, line);
  }
  if (record->file_count == 0) {
    return read_own_line(reader, line);
  }

  // Behind the files, only another one can come, or the settings.
  if (record->settings_sha256 != NULL) {
    return refuse_line(reader, PROVENANCE_PART_SETTINGS, 0);
  }
  return refuse_line(reader, PROVENANCE_PART_FILE, record->file_count);
}

/**
 * Read everything behind the head of a record.
 *
 * @param struct record_reader *reader
 *   The reader.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM or PROVENANCE_NO_MEMORY.
 */
static enum provenance_status read_facts(struct record_reader *reader) {
  while (reader->rest[0] != '\0') {
    char *line = take_line(reader);
    if (str_text_after(line, NAME_SETTINGS ":") != NULL) {
      return read_settings(reader, line);
    }
    enum provenance_status status = read_fact(reader, line);
    if (status != PROVENANCE_OK) {
      return status;
    }
  }
  if (reader->reading->record.settings_sha256 == NULL) {
    return PROVENANCE_OK;
  }

  // The head has promised settings, so the file was cut off.
  reader->line++;
  return refuse_line(reader, PROVENANCE_PART_SETTINGS, 0);
}

/**
 * Read a whole record from the text of a reading.
 *
 * @param struct provenance_reading *reading
 *   The reading, which has the text.
 * @param struct provenance_error *error
 *   Receives the reason of a refusal. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, PROVENANCE_WRONG_FORM or PROVENANCE_NO_MEMORY.
 */
static enum provenance_status read_text(struct provenance_reading *reading, struct provenance_error *error) {
  struct record_reader reader = {.reading = reading, .rest = reading->text, .error = error};
  enum provenance_status status = read_command(&reader);
  if (status == PROVENANCE_OK) {
    status = read_build(&reader);
  }
  if (status == PROVENANCE_OK) {
    status = read_settings_sha256(&reader);
  }
  return (status == PROVENANCE_OK) ? read_facts(&reader) : status;
}

/**
 * Read the file of a record.
 *
 * @param const char *path
 *   The path.
 * @param size_t max_length
 *   The largest number of bytes that the file may have.
 * @param struct provenance_reading *reading
 *   An empty reading, which receives the text and the record.
 * @param struct provenance_error *error
 *   Receives the reason of a refusal. It may be NULL.
 *
 * @return enum provenance_status
 *   The answer of provenance_read().
 */
static enum provenance_status read_path(const char *path, size_t max_length, struct provenance_reading *reading, struct provenance_error *error) {
  enum provenance_status status = provenance_internal_check_kind(path, error);
  if (status != PROVENANCE_OK) {
    return status;
  }
  int system_error = 0;
  enum file_status file_status = file_get_contents(path, max_length, &reading->text, &system_error);
  status = provenance_internal_report_file(error, file_status, system_error);
  return (status == PROVENANCE_OK) ? read_text(reading, error) : status;
}

/** {@inheritdoc} */
enum provenance_status provenance_read(const char *path, size_t max_length, struct provenance_reading **reading_out, struct provenance_error *error) {
  if (reading_out == NULL) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_BAD_ARGUMENT});
  }
  *reading_out = NULL;
  struct provenance_reading *reading = provenance_internal_create_reading();
  if (reading == NULL) {
    return provenance_internal_report(error, (struct provenance_error){.status = PROVENANCE_NO_MEMORY});
  }
  enum provenance_status status = read_path(path, max_length, reading, error);
  if (status != PROVENANCE_OK) {
    provenance_reading_destroy(&reading);
  }
  *reading_out = reading;
  return status;
}
