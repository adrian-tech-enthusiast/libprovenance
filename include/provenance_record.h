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
 * @file provenance_record.h
 * @brief The record of a run: what it holds, how it is written whole, and how it is read back.
 *
 * The file has one line for each fact, "name: value", so that a person can read it and a tool can
 * compare two of them. The text of the settings comes last, byte for byte:
 *
 *     command: ./model train --seed 7 --data prices.csv
 *     commit: 3f2a91c0+v1.2.0
 *     code_version: 9b1d...
 *     config_sha256: 71c4...
 *     seed: 7
 *     input: prices.csv (training) sha256 5e88... last id 7
 *     config:
 *     { "layers": 2 }
 *
 * - The first three lines are in every record.
 * - "config_sha256" and "config:" are there when the record has settings. The library calculates
 *   the SHA-256 from the text.
 * - The lines of the program's own stand between them, in the order of the caller, and behind them
 *   one line "input" for each file.
 *
 * No time is written, so a second run with the same facts gives the same file.
 */

#ifndef PROVENANCE_RECORD_H
#define PROVENANCE_RECORD_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <file_options.h>
#include "provenance_status_codes.h"

/**
 * The limit that takes the file of a record of every length. A limit of 0 is refused.
 */
#define PROVENANCE_NO_LIMIT SIZE_MAX

/**
 * A line of the program's own, such as the seed of a run.
 */
struct provenance_line {

  /**
   * The name. It is not empty, has no colon and no line break, and is none of the names that the
   * library writes itself: "command", "commit", "code_version", "config_sha256", "input" and
   * "config".
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The value: any text without a line break, also an empty one.
   *
   * @var const char *value.
   */
  const char *value;
};

/**
 * A file that a run has read.
 */
struct provenance_file {

  /**
   * The path, as the run opened it. It is not empty and has no line break. It may have spaces,
   * colons and brackets.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * What the file was for, in a word of the program, such as "training". It is not empty, and has
   * no bracket and no line break.
   *
   * @var const char *role.
   */
  const char *role;

  /**
   * The SHA-256 of its bytes: 64 hexadecimal digits in lowercase.
   *
   * @var const char *sha256.
   */
  const char *sha256;

  /**
   * What the program wants to say behind the SHA-256, such as "last id 7". It has no line break, no
   * "(" at its beginning and no " (" inside, because the last " (" of a line begins the role. NULL
   * and the empty text write nothing. A record that was read has the empty text for none.
   *
   * @var const char *note.
   */
  const char *note;
};

/**
 * What a record holds. The texts belong to whoever filled it: the caller for a record that it
 * writes, and the reading for one that was read.
 *
 * A record in which every field is 0 is refused, because it has no commit.
 */
struct provenance_record {

  /**
   * The arguments of the command line, with the name of the program first. None has a line break.
   * They are written with one space between them, so nobody can take them apart again: a record
   * that was read has the whole command as one argument, or none when the line was empty.
   *
   * @var const char *const *arguments.
   */
  const char *const *arguments;

  /**
   * How many there are. With 0, arguments may be NULL.
   *
   * @var size_t argument_count.
   */
  size_t argument_count;

  /**
   * The commit that the program was built from, as its build knows it. It has no line break, and
   * may be empty. provenance_is_built_from() reads the form "hash+tag,tag".
   *
   * @var const char *commit.
   */
  const char *commit;

  /**
   * The version of the code: a SHA-256 over the sources, as 64 hexadecimal digits in lowercase,
   * which the build calculates.
   *
   * @var const char *code_version.
   */
  const char *code_version;

  /**
   * The lines of the program's own, in the order in which they are written. NULL with a count
   * of 0. Two of them may have the same name, and provenance_find_value() gives the first.
   *
   * @var const struct provenance_line *lines.
   */
  const struct provenance_line *lines;

  /**
   * How many there are.
   *
   * @var size_t line_count.
   */
  size_t line_count;

  /**
   * The files that the run has read, in the order in which they are written. NULL with a count
   * of 0. provenance_files_entries() gives the ones of a list.
   *
   * @var const struct provenance_file *files.
   */
  const struct provenance_file *files;

  /**
   * How many there are.
   *
   * @var size_t file_count.
   */
  size_t file_count;

  /**
   * The text of the settings, as the program has read it, or NULL for a run without settings. It
   * is written at the end, byte for byte, so it may have line breaks.
   *
   * @var const char *settings.
   */
  const char *settings;

  /**
   * The SHA-256 of the settings, as 64 hexadecimal digits in lowercase. For a record that is
   * written it may be NULL, and the library calculates it. One that is not that of the text is
   * refused. A record that was read has the one of its file, which was compared with the text. It
   * is NULL without settings.
   *
   * @var const char *settings_sha256.
   */
  const char *settings_sha256;
};

/**
 * A record that was read from a file, with the memory that its texts stand in. Its fields are for
 * the library alone.
 */
struct provenance_reading;

/**
 * Check that a record can be written: every text that it needs is there, and none breaks the form
 * of the file.
 *
 * A program asks before its work begins, with what it knows then: the command line and what it was
 * built from. So it doesn't find out after hours that an argument has a line break.
 *
 * @param const struct provenance_record *record
 *   The record.
 * @param struct provenance_error *error
 *   Receives the part that is wrong, and which one of several it is. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK when provenance_write() would write it. PROVENANCE_WRONG_FORM for a text that
 *   breaks the form: the fields of the structs say what each one may hold. PROVENANCE_BAD_ARGUMENT
 *   for a record that is NULL, and for a text or a list that is NULL where the record needs one.
 */
enum provenance_status provenance_check_record(const struct provenance_record *record, struct provenance_error *error);

/**
 * Write a record to a file, which appears whole or not at all.
 *
 * An earlier file at the path is replaced only when the new one is complete, also when the disk is
 * full or the program is stopped in the middle. The record itself is never changed.
 *
 * @param const struct provenance_record *record
 *   The record. It has to pass provenance_check_record(), and nothing is written when it doesn't.
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk, as libfile has it.
 * @param struct provenance_error *error
 *   Receives the reason, and the system's number for a write that failed. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK when the file has the record. What provenance_check_record() gives for a record
 *   that can't be written. PROVENANCE_WRITE_FAILED when the system refuses, such as a full disk,
 *   PROVENANCE_MISSING when the folder isn't there, PROVENANCE_WRONG_KIND for a path that leads to
 *   a folder, a pipe or a device, and PROVENANCE_IN_USE while another program writes the same
 *   file: an earlier file is as it was then. After PROVENANCE_NAME_NOT_SYNCED, which only
 *   FILE_SYNCED can give, the new record is in its place, and its folder isn't on the disk.
 *   PROVENANCE_NO_MEMORY, and PROVENANCE_BAD_ARGUMENT for a path that is NULL and for a value that
 *   is no enum file_sync.
 */
enum provenance_status provenance_write(const struct provenance_record *record, const char *path, enum file_sync sync, struct provenance_error *error);

/**
 * Write a record to an open stream, for a program that writes its files in a way of its own.
 *
 * It writes the same bytes as provenance_write(), and doesn't close the stream. A stream keeps the
 * last part of its text for a while, so a full disk can show only when the program calls fflush()
 * or fclose(). Look at their answer too.
 *
 * @param const struct provenance_record *record
 *   The record. It has to pass provenance_check_record(), and nothing is written when it doesn't.
 * @param FILE *stream
 *   The stream.
 * @param struct provenance_error *error
 *   Receives the reason, and the system's number for a write that failed. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK when the stream took the record. What provenance_check_record() gives for a
 *   record that can't be written, and PROVENANCE_BAD_ARGUMENT for a stream that is NULL or was set
 *   to wide characters. PROVENANCE_WRITE_FAILED when the stream didn't take all of the record. It
 *   is the answer for an earlier read or write on the stream that failed, too: nothing is written
 *   then, and the system's number is 0.
 */
enum provenance_status provenance_write_text(const struct provenance_record *record, FILE *stream, struct provenance_error *error);

/**
 * Read a record from a file.
 *
 * The lines have to be those that provenance_write() writes, in its order. So a file that ends in
 * the middle of a line is refused, and so is one without the settings that its line "config_sha256"
 * promises, or with settings that have another SHA-256. A file without that line can end behind
 * each of its lines from the third one on, so nobody sees that more lines stood there.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The largest number of bytes that the file may have. PROVENANCE_NO_LIMIT takes every file, and
 *   0 is refused.
 * @param struct provenance_reading **reading_out
 *   Receives the reading, which the caller frees with provenance_reading_destroy(). It receives
 *   NULL when the answer isn't PROVENANCE_OK.
 * @param struct provenance_error *error
 *   Receives the reason: the line at which the reading stopped and the part that it expected
 *   there, or the system's number. For settings that don't have the SHA-256 of their file, it is
 *   PROVENANCE_PART_SETTINGS without a line. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK for a record. PROVENANCE_WRONG_FORM when a line is missing or has another form,
 *   and when the settings or their SHA-256 were changed. PROVENANCE_MISSING when nothing stands at
 *   the path, PROVENANCE_WRONG_KIND for a folder, a pipe or a device, PROVENANCE_TOO_LARGE for a
 *   file above the limit, PROVENANCE_READ_FAILED when the system refuses, PROVENANCE_NO_MEMORY, and
 *   PROVENANCE_BAD_ARGUMENT for a pointer that is NULL and for a limit of 0.
 */
enum provenance_status provenance_read(const char *path, size_t max_length, struct provenance_reading **reading_out, struct provenance_error *error);

/**
 * Give the record of a reading.
 *
 * @param const struct provenance_reading *reading
 *   The reading.
 *
 * @return const struct provenance_record*
 *   The record. Its texts are there until the reading is destroyed. Written again, it gives the
 *   bytes of the file that it was read from. Who prints one of them replaces its control characters
 *   first, because anybody can have written the file. NULL when the reading is NULL.
 */
const struct provenance_record* provenance_reading_record(const struct provenance_reading *reading);

/**
 * Free a reading and the record that it gave, and set the caller's pointer to NULL.
 *
 * @param struct provenance_reading **reading
 *   The address of the pointer to the reading. NULL is allowed, and so is a pointer that is NULL:
 *   nothing happens then.
 */
void provenance_reading_destroy(struct provenance_reading **reading);

/**
 * Find the value of a line of the program's own.
 *
 * @param const struct provenance_record *record
 *   The record.
 * @param const char *name
 *   The name of the line.
 *
 * @return const char*
 *   The value of the first line with this name. It is a text of the record, so nobody frees it.
 *   NULL when no line has the name, and when a pointer is NULL.
 */
const char* provenance_find_value(const struct provenance_record *record, const char *name);

#endif // PROVENANCE_RECORD_H
