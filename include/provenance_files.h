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
 * @file provenance_files.h
 * @brief The list of the files that a run reads, each with the SHA-256 of the bytes that were
 *   used.
 *
 * A result depends on every file that the run has read. So each one is opened once, hashed, read
 * by the program, and hashed again. The list keeps a path once, and refuses a second file with
 * the same path and other contents.
 */

#ifndef PROVENANCE_FILES_H
#define PROVENANCE_FILES_H

#include <stddef.h>
#include <stdio.h>
#include "provenance_record.h"
#include "provenance_status_codes.h"

/**
 * The files of a run, in the order in which they were added. Its fields are for the library
 * alone.
 *
 * The list has no lock. Several threads can have a list each, and two that share one need a lock of
 * the program around each call.
 */
struct provenance_files;

/**
 * Read an open file, for provenance_files_read().
 *
 * @param FILE *stream
 *   The file, at its start. It gives bytes, and no wide characters. It belongs to the library: the
 *   function doesn't close it.
 * @param void *context
 *   What the caller of provenance_files_read() has given for it.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK when it has read what it needs. Any other status when it failed: what it has
 *   read must be thrown away then.
 */
typedef enum provenance_status (*provenance_reader_function)(FILE *stream, void *context);

/**
 * A file to read, and what reads it.
 */
struct provenance_request {

  /**
   * The path of the file.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * What the file is for, as in struct provenance_file.
   *
   * @var const char *role.
   */
  const char *role;

  /**
   * The function that reads the file, or NULL for a file that is only hashed.
   *
   * @var provenance_reader_function reader.
   */
  provenance_reader_function reader;

  /**
   * What the reader gets. It may be NULL.
   *
   * @var void *context.
   */
  void *context;
};

/**
 * Make an empty list.
 *
 * @return struct provenance_files*
 *   The list, which the caller frees with provenance_files_destroy(). NULL without memory: the
 *   functions that add a file refuse such a list, so a program that overlooks it here hears of it
 *   at the first file.
 */
struct provenance_files* provenance_files_create(void);

/**
 * Free a list and the texts of its files, and set the caller's pointer to NULL.
 *
 * @param struct provenance_files **files
 *   The address of the pointer to the list. NULL is allowed, and so is a pointer that is NULL:
 *   nothing happens then.
 */
void provenance_files_destroy(struct provenance_files **files);

/**
 * Read a file with a function of the caller, and put it into a list.
 *
 * The file is opened once. It is hashed, read by the reader, and hashed again. A file that has
 * changed in between is refused, and so is a pipe or a device, which can't be read a second time.
 * It goes into the list as provenance_files_add() puts it there, without a note.
 *
 * One change stays unnoticed: the stream keeps the block that it read last, so a reader that stops
 * in the first block of a file doesn't see that this block has changed since, and neither does the
 * second hash. The SHA-256 is right all the same: it is the one of the bytes that the reader got.
 *
 * A program that wants a file read and checked in this way, and writes no record, makes a list for
 * it and throws it away.
 *
 * @param struct provenance_files *files
 *   The list.
 * @param const struct provenance_request *request
 *   The file, and what reads it.
 * @param struct provenance_error *error
 *   Receives the reason, and the system's number for a read that failed. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK when the file was read and stands in the list. PROVENANCE_MISSING when nothing
 *   stands at the path: the reader wasn't called, and the list is as it was. PROVENANCE_WRONG_KIND
 *   for a folder, a pipe or a device. PROVENANCE_CALLBACK_FAILED when the reader gave another
 *   status than PROVENANCE_OK. PROVENANCE_FILE_CHANGED when the file changed while it was read, or
 *   the list has its path with other contents. PROVENANCE_READ_FAILED when the system refuses, and
 *   when a read of the reader failed and the reader gave PROVENANCE_OK all the same.
 *   PROVENANCE_WRONG_FORM for a path or a role that a record can't hold, PROVENANCE_NO_MEMORY, and
 *   PROVENANCE_BAD_ARGUMENT for a list, a request, a path or a role that is NULL: nothing was read
 *   then. After every answer but PROVENANCE_OK the list is as it was, and what the reader has read
 *   must be thrown away.
 */
enum provenance_status provenance_files_read(struct provenance_files *files, const struct provenance_request *request, struct provenance_error *error);

/**
 * Put a file with a known SHA-256 into a list, unless it is there already.
 *
 * A run can read a file twice, and it must be the same one both times. So a path that the list
 * has with the same SHA-256 is no mistake, and changes nothing. The role and the note of the first
 * time stay.
 *
 * @param struct provenance_files *files
 *   The list.
 * @param const struct provenance_file *file
 *   The file. Its texts are copied.
 * @param struct provenance_error *error
 *   Receives the reason. It may be NULL.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK when the list has the file. PROVENANCE_FILE_CHANGED when it has the path with
 *   another SHA-256. PROVENANCE_WRONG_FORM for a text that a record can't hold,
 *   PROVENANCE_NO_MEMORY, and PROVENANCE_BAD_ARGUMENT for a list, a file, a path, a role or a
 *   SHA-256 that is NULL. After every answer but PROVENANCE_OK the list is as it was.
 */
enum provenance_status provenance_files_add(struct provenance_files *files, const struct provenance_file *file, struct provenance_error *error);

/**
 * Put a file into a list whose text the program has read as a whole. The SHA-256 is calculated
 * from the text.
 *
 * @param struct provenance_files *files
 *   The list.
 * @param const struct provenance_file *file
 *   The path, the role and the note of the file. Its SHA-256 isn't read, and may be NULL.
 * @param const char *text
 *   All that the file holds. A text has no zero byte.
 * @param struct provenance_error *error
 *   Receives the reason. It may be NULL.
 *
 * @return enum provenance_status
 *   As for provenance_files_add(). A text that is NULL is PROVENANCE_BAD_ARGUMENT.
 */
enum provenance_status provenance_files_add_text(struct provenance_files *files, const struct provenance_file *file, const char *text, struct provenance_error *error);

/**
 * Tell how many files a list has.
 *
 * @param const struct provenance_files *files
 *   The list.
 *
 * @return size_t
 *   The number of files. 0 for a list that is NULL.
 */
size_t provenance_files_count(const struct provenance_files *files);

/**
 * Give the files of a list, for the record of the run.
 *
 * @param const struct provenance_files *files
 *   The list.
 *
 * @return const struct provenance_file*
 *   The files, in the order in which they were added, as many as provenance_files_count() says.
 *   They are there until the next file is added or the list is destroyed. NULL for an empty list
 *   and for one that is NULL.
 */
const struct provenance_file* provenance_files_entries(const struct provenance_files *files);

#endif // PROVENANCE_FILES_H
