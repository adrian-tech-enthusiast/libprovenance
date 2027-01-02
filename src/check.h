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
 * @file check.h
 * @brief Check a whole record, and calculate the SHA-256 of its settings on the way.
 */

#ifndef CHECK_H
#define CHECK_H

#include <sha256.h>
#include "../include/provenance_record.h"
#include "../include/provenance_status_codes.h"

/**
 * Calculate the SHA-256 of a text.
 *
 * @param const char *text
 *   The text, without its zero byte.
 * @param char *sha256_out
 *   Receives the digits. It has SHA256_HEX_SIZE bytes.
 *
 * @return enum provenance_status
 *   PROVENANCE_OK, or PROVENANCE_TOO_LARGE for more bytes than a SHA-256 takes: 2^61.
 */
enum provenance_status provenance_internal_hash_text(const char *text, char *sha256_out);

/**
 * Check that a record can be written, as provenance_check_record() says it.
 *
 * @param const struct provenance_record *record
 *   The record, or NULL.
 * @param char *settings_sha256_out
 *   Receives the SHA-256 of the settings, and the empty text for a record without settings. It has
 *   SHA256_HEX_SIZE bytes, and holds nothing of use when the record is refused.
 * @param struct provenance_error *error
 *   Receives the part that is wrong. It may be NULL.
 *
 * @return enum provenance_status
 *   The answer of provenance_check_record().
 */
enum provenance_status provenance_internal_check_record(const struct provenance_record *record, char *settings_sha256_out, struct provenance_error *error);

#endif // CHECK_H
