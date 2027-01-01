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
 * @file status_codes.c
 * @brief The sentence for each status, and the word for each part of a record.
 */

#include "../include/provenance_status_codes.h"
#include "form.h"

/** {@inheritdoc} */
const char* provenance_status_text(enum provenance_status status) {
  switch (status) {
    case PROVENANCE_OK:
      return "It worked.";
    case PROVENANCE_BAD_ARGUMENT:
      return "An argument of the call is wrong.";
    case PROVENANCE_NO_MEMORY:
      return "There is not enough memory.";
    case PROVENANCE_TOO_LARGE:
      return "The file of the record is larger than the limit.";
    case PROVENANCE_WRONG_FORM:
      return "A text doesn't have the form that a record needs.";
    case PROVENANCE_READ_FAILED:
      return "A file can't be read.";
    case PROVENANCE_WRITE_FAILED:
      return "The file of the record can't be written.";
    case PROVENANCE_CALLBACK_FAILED:
      return "The function that reads the file failed.";
    case PROVENANCE_MISSING:
      return "There is no such file or folder.";
    case PROVENANCE_WRONG_KIND:
      return "The path leads to a folder, a pipe or a device, and not to a file.";
    case PROVENANCE_FILE_CHANGED:
      return "A file has changed since it was read.";
    case PROVENANCE_IN_USE:
      return "Another program is writing the same record.";
    case PROVENANCE_NAME_NOT_SYNCED:
      return "The record is written, but the name of its file may not be on the disk.";
    default:
      return "This number is no status of libprovenance.";
  }
}

/** {@inheritdoc} */
const char* provenance_part_name(enum provenance_part part) {
  switch (part) {
    case PROVENANCE_PART_COMMAND:
      return NAME_COMMAND;
    case PROVENANCE_PART_COMMIT:
      return NAME_COMMIT;
    case PROVENANCE_PART_CODE_VERSION:
      return NAME_CODE_VERSION;
    case PROVENANCE_PART_SETTINGS_SHA256:
      return NAME_SETTINGS_SHA256;
    case PROVENANCE_PART_LINE:
      return "line";
    case PROVENANCE_PART_FILE:
      return NAME_FILE;
    case PROVENANCE_PART_SETTINGS:
      return NAME_SETTINGS;
    case PROVENANCE_PART_NONE:
    default:
      return "";
  }
}
