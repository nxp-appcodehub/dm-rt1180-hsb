/*
 * SPDX-FileCopyrightText: Copyright (c) 2023-2024 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.

 * See README.md for detailed information.
 */

#pragma once
#include <stdint.h>
#include <stddef.h>

/*
 * CRC32 (IEEE 802.3) — zlib compatible, stateful API
 *
 *  - Polynomial (reflected): 0xEDB88320
 *  - Initial value: 0xFFFFFFFF
 *  - Final XOR:    0xFFFFFFFF
 *  - Byte/bit order: identical to zlib.crc32()
 *
 * API:
 *   typedef struct { uint32_t crc; } crc32_ctx_t;
 *   void     crc32_init  (crc32_ctx_t *ctx);
 *   void     crc32_update(crc32_ctx_t *ctx, const void *data, size_t len);
 *   void     crc32_update_byte(crc32_ctx_t *ctx, uint8_t b); // optional helper
 *   uint32_t crc32_get   (const crc32_ctx_t *ctx);           // final value (zlib-style)
 *
 * Convenience one-shot:
 *   uint32_t crc32_calc(const void *data, size_t len);
 */

typedef struct {
    uint32_t crc;  // running (internal) CRC state
} crc32_ctx_t;


void crc32_init(crc32_ctx_t *ctx);
void crc32_update(crc32_ctx_t *ctx, const void *data, size_t len);

void crc32_update_byte(crc32_ctx_t *ctx, uint8_t b);
uint32_t crc32_get(const crc32_ctx_t *ctx);

uint32_t crc32_calc(const void *data, size_t len);

/* Optional: endian swap helper for RoCEv2 wire order */
uint32_t crc32_swap_bytes(uint32_t v);