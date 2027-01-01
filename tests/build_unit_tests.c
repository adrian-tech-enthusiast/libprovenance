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
 * @file build_unit_tests.c
 * @brief The tests of what a program was built from.
 */

#include <stdbool.h>
#include <stddef.h>
#include <test.h>
#include "../include/provenance_build.h"
#include "build_unit_tests.h"

/**
 * A question about a program, and its answer.
 */
struct build_question {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The commit of the program.
   *
   * @var const char *commit.
   */
  const char *commit;

  /**
   * The tag.
   *
   * @var const char *tag.
   */
  const char *tag;

  /**
   * The answer.
   *
   * @var bool is_built_from.
   */
  bool is_built_from;
};

/**
 * The questions.
 */
static const struct build_question questions[] = {
  {"the only tag", "3f2a91c0+v1.2.0", "v1.2.0", true},
  {"the first of three tags", "3f2a91c0+v1.2.0,stable,last", "v1.2.0", true},
  {"the second of three tags", "3f2a91c0+v1.2.0,stable,last", "stable", true},
  {"the last of three tags", "3f2a91c0+v1.2.0,stable,last", "last", true},
  {"a tag that isn't there", "3f2a91c0+v1.2.0,stable", "v1.3.0", false},
  {"the beginning of a tag", "3f2a91c0+v1.2.0", "v1.2", false},
  {"a tag that goes on", "3f2a91c0+v1.2", "v1.2.0", false},
  {"the end of a tag", "3f2a91c0+v1.2.0", "1.2.0", false},
  {"two tags at once", "3f2a91c0+v1.2.0,stable", "v1.2.0,stable", false},
  {"a commit without tags", "3f2a91c0", "v1.2.0", false},
  {"the hash is no tag", "3f2a91c0+v1.2.0", "3f2a91c0", false},
  {"an empty commit", "", "v1.2.0", false},
  {"a changed file", "3f2a91c0-dirty+v1.2.0", "v1.2.0", false},
  {"a changed file and no tags", "3f2a91c0-dirty", "v1.2.0", false},
  {"a tag with the word of a changed file", "3f2a91c0+v1-dirty,v1.2.0", "v1.2.0", true},
  {"this tag itself", "3f2a91c0+v1-dirty,v1.2.0", "v1-dirty", true},
  {"a tag with a plus", "3f2a91c0+v1+2", "v1+2", true},
  {"an empty tag", "3f2a91c0+", "", false},
  {"an empty tag between two", "3f2a91c0+a,,b", "", false},
  {"a tag behind an empty one", "3f2a91c0+a,,b", "b", true},
  {"no commit", NULL, "v1.2.0", false},
  {"no tag", "3f2a91c0+v1.2.0", NULL, false},
};

/** {@inheritdoc} */
size_t run_build_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(questions) / sizeof(questions[0]); i++) {
    unit_test_begin_case(questions[i].name);
    bool is_built_from = provenance_is_built_from(questions[i].commit, questions[i].tag);
    failure_count += unit_test_bool("provenance_is_built_from()", is_built_from, questions[i].is_built_from);
  }
  unit_test_end_case();
  return failure_count;
}
