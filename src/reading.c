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
 * @file reading.c
 * @brief The memory of a record that was read, and the questions about a record.
 */

#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include "reading.h"

/** {@inheritdoc} */
struct provenance_reading* provenance_internal_create_reading(void) {
  struct provenance_reading *reading = allocator_allocate_zeroed(1, sizeof(*reading));
  if (reading != NULL) {
    allocator_list_start(&reading->lines, sizeof(struct provenance_line));
    allocator_list_start(&reading->files, sizeof(struct provenance_file));
  }
  return reading;
}

/** {@inheritdoc} */
const struct provenance_record* provenance_reading_record(const struct provenance_reading *reading) {
  return (reading != NULL) ? &reading->record : NULL;
}

/** {@inheritdoc} */
void provenance_reading_destroy(struct provenance_reading **reading) {
  if (reading == NULL || *reading == NULL) {
    return;
  }
  allocator_list_free(&(*reading)->lines);
  allocator_list_free(&(*reading)->files);
  allocator_free((*reading)->text);
  allocator_free(*reading);
  *reading = NULL;
}

/** {@inheritdoc} */
const char* provenance_find_value(const struct provenance_record *record, const char *name) {
  if (record == NULL || name == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < record->line_count; i++) {
    if (strcmp(record->lines[i].name, name) == 0) {
      return record->lines[i].value;
    }
  }
  return NULL;
}
