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
 * @file provenance_status_codes.h
 * @brief All answers of libprovenance: how a call ended, the error with its place and its sentence,
 *   and a sentence for each status.
 */

#ifndef PROVENANCE_STATUS_CODES_H
#define PROVENANCE_STATUS_CODES_H

#include <stddef.h>

/**
 * The room for the sentence of an error, with its closing zero byte: what provenance_error_text()
 * writes.
 */
#define PROVENANCE_ERROR_TEXT_SIZE 384

/**
 * How a call ended.
 */
enum provenance_status {

  /**
   * It worked.
   */
  PROVENANCE_OK = 0,

  /**
   * The call is wrong: a pointer that it needs is NULL, a limit is 0, or a value is none of its
   * enum.
   */
  PROVENANCE_BAD_ARGUMENT = 1,

  /**
   * There is not enough memory.
   */
  PROVENANCE_NO_MEMORY = 2,

  /**
   * The file of a record has more bytes than the limit of the call, or a text has more than a
   * SHA-256 takes.
   */
  PROVENANCE_TOO_LARGE = 3,

  /**
   * A text doesn't have the form that a record needs. When a record is written or checked, it is
   * a text of the caller, such as an argument with a line break. When one is read, it is a line of
   * the file that is missing or has another form. The error says which one.
   */
  PROVENANCE_WRONG_FORM = 4,

  /**
   * The system could not open or read a file. The error has the system's number.
   */
  PROVENANCE_READ_FAILED = 5,

  /**
   * The system could not write the file of a record. The error has the system's number.
   */
  PROVENANCE_WRITE_FAILED = 6,

  /**
   * The function of the caller that reads a file said that it failed.
   */
  PROVENANCE_CALLBACK_FAILED = 7,

  /**
   * Nothing stands at the path of a file to read, or the folder of a file to write isn't there. A
   * program for which a file may be missing goes on.
   */
  PROVENANCE_MISSING = 8,

  /**
   * The path leads to a folder, a pipe or a device, and not to a file. A pipe can't be read a
   * second time, so nobody can say what was read. The system's number is EISDIR for a folder.
   */
  PROVENANCE_WRONG_KIND = 9,

  /**
   * A file isn't what it was: it changed while it was read, or the list has the same path with
   * other contents.
   */
  PROVENANCE_FILE_CHANGED = 10,

  /**
   * Another program or thread is writing the same record right now. A second call a moment later
   * can work.
   */
  PROVENANCE_IN_USE = 11,

  /**
   * The record is in its place, and waiting until the name of its file is on the disk has failed.
   * The error has the system's number. Only FILE_SYNCED can give it.
   */
  PROVENANCE_NAME_NOT_SYNCED = 12,
};

/**
 * The part of a record that an error is about.
 */
enum provenance_part {

  /**
   * No part: the reason is not in the record.
   */
  PROVENANCE_PART_NONE = 0,

  /**
   * The command line, or one of its arguments.
   */
  PROVENANCE_PART_COMMAND,

  /**
   * The commit.
   */
  PROVENANCE_PART_COMMIT,

  /**
   * The version of the code.
   */
  PROVENANCE_PART_CODE_VERSION,

  /**
   * The SHA-256 of the settings.
   */
  PROVENANCE_PART_SETTINGS_SHA256,

  /**
   * A line of the program's own: its name or its value.
   */
  PROVENANCE_PART_LINE,

  /**
   * A file of the record: its path, its role, its SHA-256 or its note.
   */
  PROVENANCE_PART_FILE,

  /**
   * The text of the settings, or the line in front of it.
   */
  PROVENANCE_PART_SETTINGS,

  /**
   * The file that a call for a list of files got, before it is one of a record.
   */
  PROVENANCE_PART_GIVEN_FILE,

  /**
   * The list of files itself, which is NULL.
   */
  PROVENANCE_PART_LIST,
};

/**
 * Why a call was refused, and where the reason stands. A call that takes one fills it in every
 * case: after PROVENANCE_OK the status is PROVENANCE_OK, and all other fields are 0.
 */
struct provenance_error {

  /**
   * The status that the call gave. provenance_error_text() writes the sentence.
   *
   * @var enum provenance_status status.
   */
  enum provenance_status status;

  /**
   * The part of the record that is wrong, for PROVENANCE_WRONG_FORM and PROVENANCE_BAD_ARGUMENT.
   * PROVENANCE_PART_NONE when the reason is not in the record.
   *
   * @var enum provenance_part part.
   */
  enum provenance_part part;

  /**
   * Which one of several it is, counted from 0: the argument, the line of the program's own, or
   * the file. 0 for a part of which a record has one.
   *
   * @var size_t place.
   */
  size_t place;

  /**
   * The line of the file that was read, counted from 1, at which the reading stopped. 0 when no
   * line of a file is the reason.
   *
   * @var size_t line.
   */
  size_t line;

  /**
   * The number that the system gave, as errno has it: for a read or a write that failed, a missing
   * file, a path of a wrong kind, and a name that may not be on the disk. 0 for every other status,
   * and for a failed read that a reader has overlooked: nobody knows its number any more.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * Give the sentence for a status, for a message.
 *
 * @param enum provenance_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English, with a point at its end. It is a constant, so nobody frees it. A
 *   number that is no status gives a sentence that says so.
 */
const char* provenance_status_text(enum provenance_status status);

/**
 * Write the whole sentence of an error, such as "Text 3 of the command line, counted from 1, has a
 * line break." or "A file can't be read. The system says: Permission denied.". The error has no
 * path, so the program writes the one of the call in front of the sentence.
 *
 * What the system says is in the language that the program has set.
 *
 * @param const struct provenance_error *error
 *   The error. NULL, and an error without a refusal, give the empty text.
 * @param char text_out[static PROVENANCE_ERROR_TEXT_SIZE]
 *   Receives the sentence, which always fits and ends with a zero byte. It begins with a small
 *   letter, because a program has words of its own in front of it, and it ends with a point.
 */
void provenance_error_text(const struct provenance_error *error, char text_out[static PROVENANCE_ERROR_TEXT_SIZE]);

#endif // PROVENANCE_STATUS_CODES_H
