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

 * Modified by NXP 2026

 * Convert implementation to FreeRTOS, update to enumeration protocol v2 (serialize vendor info in bootp packet),
 * change to conditional definitions of ntohl, htonl, ntohs, htons.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "lwip/api.h"
#include "lwip/prot/udp.h"
#include "lwip/prot/ip4.h"

// we're on LE, so we need to swap the bytes
#ifndef htonl
#define ntohl(x) __builtin_bswap32(x)
#define htonl(x) __builtin_bswap32(x)
#define ntohs(x) __builtin_bswap16(x)
#define htons(x) __builtin_bswap16(x)
#endif

// Constants for enumeration packet v2
#define BOOTP_CHADDR_SIZE 16u
#define BOOTP_SNAME_SIZE 64u
#define BOOTP_FILE_SIZE 128u
#define BOOTP_VEND_SIZE 64u


typedef struct __attribute__((packed)) {
    uint8_t op;                      // Message op code / message type
    uint8_t hardware_type;           // Hardware address type
    uint8_t hardware_address_length; // Hardware address length
    uint8_t hops;                    // Client sets to zero, optionally used by gateways
    uint32_t transaction_id;         // Transaction ID
    uint16_t seconds;               // Seconds elapsed since client started trying to boot
    uint16_t flags;                 // Flags
    uint32_t client_ip_address;     // Client IP address
    uint32_t your_ip_address;       // 'Your' IP address
    uint32_t server_ip_address;     // Server IP address
    uint32_t gateway_ip_address;    // Gateway IP address
    uint8_t hardware_address[BOOTP_CHADDR_SIZE];   // Client hardware address
    char server_hostname[BOOTP_SNAME_SIZE];       // Server hostname
    char boot_file_name[BOOTP_FILE_SIZE];       // Boot file name
    uint8_t vend[BOOTP_VEND_SIZE];  // Vendor-specific area (64 bytes) - contains serialized data
} enumeration_packet_v2_t;



typedef struct __attribute__((packed)) {
    uint8_t op_code;
    uint8_t flags;
    uint16_t pkey;
    uint32_t qp_becn;
    uint32_t psn_ack;
    uint64_t address;
    uint32_t rkey;
    uint32_t size;
    uint32_t imm_data;
    uint8_t payload[1024];
    uint32_t crc32;
} rocev2_packet;


typedef struct __attribute__((packed)) {
    struct ip_hdr iphdr;
    struct udp_hdr udphdr;
    rocev2_packet data;
} data_packet;

typedef struct {
     struct netconn *enumerator;
     struct netconn *control;
     struct netconn *data;
     uint8_t enumeration_packet[sizeof(enumeration_packet_v2_t)];
     uint8_t control_recv_buf[1024];
     uint16_t host_port;
     ip_addr_t host_ip;
     bool streaming_enabled;
     data_packet packet;
    u16_t ip_id;
    int packet_count;
} hololink_client_t;

// constexpr uint32_t HOLOLINK_LITE_BOARD_ID = 2u;
// constexpr uint32_t HOLOLINK_100G_BOARD_ID = 3u;
// constexpr uint32_t MICROCHIP_POLARFIRE_BOARD_ID = 4u;
// constexpr uint32_t HOLOLINK_NANO_BOARD_ID = 5u;

#define HOLOLINK_LITE_BOARD_ID 2u
#define HOLOLINK_100G_BOARD_ID 3u
#define MICROCHIP_POLARFIRE_BOARD_ID 4u
#define HOLOLINK_NANO_BOARD_ID 5u

#define CPNX_VERSION 0x2507

#define HOLOLINK_BOOTP_REQUEST_PORT 12267
#define HOLOLINK_BOOTP_RESPONSE_PORT 12268

#define HOLOLINK_CONTROL_PORT 8192

#define HOLOLINK_VENDOR_ID 0x4E564441
#define HOLOLINK_VENDOR_TAG 0xE0

#define HOLOLINK_ENUM_VERSION 0x02
#define HOLOLINK_VENDOR_TAG_LENGTH 37 // Length of vendor data (excluding tag and length bytes)

void hololink_init(hololink_client_t* client);
void hololink_send_enumeration_packet(hololink_client_t* client);
void hololink_task(void* arg);
int hololink_send(hololink_client_t* hololink_client, uint8_t* data, size_t count, uint32_t dst_offset, bool notify);