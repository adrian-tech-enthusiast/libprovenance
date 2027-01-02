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
 * @file provenance.h
 * @brief Write beside a result what it was made from, and read it back: the command, the version
 *   of the code, the files and the settings.
 *
 * This header includes one for each subject. A program that needs one subject can include that
 * header alone:
 *
 * 1. provenance_status_codes.h has all answers, and the error that says where a reason stands.
 * 2. provenance_record.h has the record, and writes and reads it.
 * 3. provenance_files.h keeps the list of the files that a run reads.
 * 4. provenance_build.h asks what a program was built from.
 *
 * What holds for all of them:
 *
 * - The library prints nothing. A call that fails says why with its status and its error.
 * - It keeps nothing between two calls. So several threads can use it at the same time, each with a
 *   record and a list of its own.
 * - Every block that it gives comes from liballocator, and goes back through the destroy function
 *   of its object.
 * - After a refusal, what the caller gave is as it was.
 */

#ifndef PROVENANCE_H
#define PROVENANCE_H

#include "provenance_build.h"
#include "provenance_files.h"
#include "provenance_record.h"
#include "provenance_status_codes.h"

#endif // PROVENANCE_H
