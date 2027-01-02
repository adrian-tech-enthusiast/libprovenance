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
 * @file planned_hash.h
 * @brief Let sha256_hash_hex() of libsha256 refuse a text when a test wants it. Otherwise it would
 *   need a text of 2^61 bytes, which no memory holds.
 *
 * The test program is linked with --wrap=sha256_hash_hex, so each call goes through
 * __wrap_sha256_hash_hex() first.
 */

#ifndef PLANNED_HASH_H
#define PLANNED_HASH_H

/**
 * Plan that the next text is too long.
 */
void plan_refused_hash(void);

#endif // PLANNED_HASH_H
