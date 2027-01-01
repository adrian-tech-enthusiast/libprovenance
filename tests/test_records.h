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
 * @file test_records.h
 * @brief A record that uses every part, the lines of its file, and the comparison of two records.
 */

#ifndef TEST_RECORDS_H
#define TEST_RECORDS_H

#include <stdbool.h>
#include "../include/provenance_record.h"

/**
 * The file that the tests write.
 */
#define TEST_PATH "run.provenance.txt"

/**
 * The SHA-256 of three texts.
 */
#define CODE_VERSION "875ef5661da43aa8b22a8a8c9b7eafe62e59d7ddcc7314879235900d41ab79d1"
#define PRICES_SHA256 "0eb6e0354782afba2e9c5708c3dacd1b4b2a36125547a363f6eaf85de2ed449b"
#define MODEL_SHA256 "ca3d163bab055381827226140568f3bef7eaac187cebd76878e0b63e9e442356"

/**
 * The settings of the record, and their SHA-256, as sha256sum gives it.
 */
#define SETTINGS "{ \"layers\": 2 }\n"
#define SETTINGS_SHA256 "5cc04660fbf302e4539f39f7f13437f91531fbd247b8c98ff7d050a47c9ce536"

/**
 * The lines of its file, one group after the other.
 */
#define COMMAND_LINE "command: ./model train --data prices (new).csv\n"
#define COMMIT_LINE "commit: 3f2a91c0+v1.2.0\n"
#define VERSION_LINE "code_version: " CODE_VERSION "\n"
#define SETTINGS_SHA256_LINE "config_sha256: " SETTINGS_SHA256 "\n"
#define SEED_LINE "seed: 7\n"
#define SOURCE_LINE "taken from: https://example.com/a: b (c)\n"
#define PRICES_LINE "input: prices (new).csv (training) sha256 " PRICES_SHA256 " last id 7\n"
#define MODEL_LINE "input: model.json (start) sha256 " MODEL_SHA256 "\n"
#define SETTINGS_LINES "config:\n" SETTINGS

/**
 * The first three lines, and the whole file.
 */
#define HEAD COMMAND_LINE COMMIT_LINE VERSION_LINE
#define WHOLE_TEXT HEAD SETTINGS_SHA256_LINE SEED_LINE SOURCE_LINE PRICES_LINE MODEL_LINE SETTINGS_LINES

/**
 * The record of WHOLE_TEXT, as a program fills it: without the SHA-256 of the settings.
 */
extern const struct provenance_record test_record;

/**
 * Compare all facts of two records. Two commands are the same when their lines are, and a note that
 * is NULL is the same as an empty one.
 *
 * @param const struct provenance_record *first
 *   One record.
 * @param const struct provenance_record *second
 *   The other one.
 *
 * @return bool
 *   True when every fact is the same. The SHA-256 of the settings isn't compared, because a record
 *   that is written may come without it.
 */
bool test_records_are_same(const struct provenance_record *first, const struct provenance_record *second);

#endif // TEST_RECORDS_H
