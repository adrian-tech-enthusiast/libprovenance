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
 * @file build.c
 * @brief Ask what a program was built from, by the text of its commit.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <str_question.h>
#include "../include/provenance_build.h"

/**
 * What the build of a program writes behind the hash when a file was changed.
 */
#define CHANGED_MARK "-dirty"

/** {@inheritdoc} */
bool provenance_is_built_from(const char *commit, const char *tag) {
  if (commit == NULL || str_is_empty(tag)) {
    return false;
  }
  const char *tags = strchr(commit, '+');
  if (tags == NULL) {
    return false;
  }

  // A tag can hold the mark too, so only the text in front of the first one counts.
  const char *mark = strstr(commit, CHANGED_MARK);
  if (mark != NULL && mark < tags) {
    return false;
  }
  for (const char *cursor = tags; cursor != NULL; cursor = strchr(&cursor[1], ',')) {
    const char *name = &cursor[1];
    size_t length = strcspn(name, ",");
    if (str_is_same_text(name, length, tag)) {
      return true;
    }
  }
  return false;
}
