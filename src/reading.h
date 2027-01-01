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
 * @file reading.h
 * @brief The memory of a record that was read.
 */

#ifndef READING_H
#define READING_H

#include <allocator_list.h>
#include "../include/provenance_record.h"

/**
 * A record that was read, and the memory that it stands in.
 */
struct provenance_reading {

  /**
   * The record. Its pointers lead into the fields below.
   *
   * @var struct provenance_record record.
   */
  struct provenance_record record;

  /**
   * The text of the file. Zero bytes stand in it where a text of the record ends.
   *
   * @var char *text.
   */
  char *text;

  /**
   * The whole command: the only argument of the record.
   *
   * @var const char *command.
   */
  const char *command;

  /**
   * The lines of the program's own, each a struct provenance_line.
   *
   * @var struct allocator_list lines.
   */
  struct allocator_list lines;

  /**
   * The files, each a struct provenance_file.
   *
   * @var struct allocator_list files.
   */
  struct allocator_list files;
};

/**
 * Make a reading without a record.
 *
 * @return struct provenance_reading*
 *   The reading, which provenance_reading_destroy() frees. NULL without memory.
 */
struct provenance_reading* provenance_internal_create_reading(void);

#endif // READING_H
