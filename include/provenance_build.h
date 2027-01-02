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
 * @file provenance_build.h
 * @brief Ask what a program was built from, by the text of its commit.
 *
 * The build of a program writes the commit as "hash", then "-dirty" when a file was changed, then
 * "+" and the tags of the commit with a comma between them: "3f2a91c0+v1.2.0", or
 * "3f2a91c0-dirty+v1.2.0,stable".
 *
 * git allows a comma in the name of a tag. Such a tag is read as two: "rel,2" has the tag "rel"
 * too. So a release has a tag without one.
 */

#ifndef PROVENANCE_BUILD_H
#define PROVENANCE_BUILD_H

#include <stdbool.h>

/**
 * Tell whether a program was built from a tag: the tag is on its commit, and no file was changed.
 *
 * @param const char *commit
 *   The commit of the program, in the form above.
 * @param const char *tag
 *   The tag. It is compared whole: "v1.2" is not the tag "v1.2.0".
 *
 * @return bool
 *   True when it was. False when the commit has no such tag, when a file was changed, and when a
 *   pointer is NULL.
 */
bool provenance_is_built_from(const char *commit, const char *tag);

#endif // PROVENANCE_BUILD_H
