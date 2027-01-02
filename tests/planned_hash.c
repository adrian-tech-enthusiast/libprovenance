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
 * @file planned_hash.c
 * @brief Let sha256_hash_hex() of libsha256 refuse a text when a test wants it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <sha256.h>
#include <sha256_status_codes.h>
#include "planned_hash.h"

/**
 * Whether the next text is refused.
 */
static bool is_planned = false;

/** {@inheritdoc} */
void plan_refused_hash(void) {
  is_planned = true;
}

/**
 * Call the real sha256_hash_hex().
 *
 * @param const void *data
 *   The bytes.
 * @param size_t length
 *   How many there are.
 * @param char *hex_out
 *   Receives the digits.
 *
 * @return enum sha256_status
 *   What it gives.
 */
enum sha256_status __real_sha256_hash_hex(const void *data, size_t length, char *hex_out);

/**
 * Calculate the SHA-256 of a text, or refuse it as planned.
 *
 * @param const void *data
 *   The bytes.
 * @param size_t length
 *   How many there are.
 * @param char *hex_out
 *   Receives the digits. It stays as it is when the text is refused.
 *
 * @return enum sha256_status
 *   What the real one gives, or SHA256_TOO_LARGE.
 */
enum sha256_status __wrap_sha256_hash_hex(const void *data, size_t length, char *hex_out);

/** {@inheritdoc} */
enum sha256_status __wrap_sha256_hash_hex(const void *data, size_t length, char *hex_out) {
  if (is_planned) {
    is_planned = false;
    return SHA256_TOO_LARGE;
  }
  return __real_sha256_hash_hex(data, length, hex_out);
}
