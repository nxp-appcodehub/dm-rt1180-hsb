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
 * use of PRINTF and netif API, add calculation of IP checksum
 */

#include "hololink.h"
#include "lwip/api.h"
#include "lwip/udp.h"
#include <string.h>
#include "crc32.h"
#include "FreeRTOS.h"
#include "task.h"
#include "lwip/inet_chksum.h"

#define CMD_WR_DWORD 0x04
#define CMD_WR_BLOCK 0x09
#define CMD_RD_DWORD 0x14
#define CMD_RD_BLOCK 0x19

// registers
#define REG_FPGA_VERSION 0x80
#define REG_FPGA_DATE 0x84
#define REG_FPGA_STATUS 0x88

// peripheral base addresses and structs
// SPI interfaces
#define REG_CLNX_SPI_CTRL 0x03000000
#define REG_CLNX_SPI_BUF  0x03000100
#define REG_CPNX_SPI_CTRL 0x03000200

#define SPI_REG_STATUS_OFFSET   0x80

#define SPI_START   0x01
#define SPI_BUSY    0x01
#define SPI_DONE    0x10

// I2C interfaces
#define REG_BL_I2C_CTRL 0x04000000
#define REG_CAM_I2C_CTRL 0x04000200

#define REG_DP_CONFIG_0 0x02000300
#define REG_DP_CONFIG_1 0x02010300

#define REG_VP_CONFIG_0 0x1000

// configuration
#define REG_NETWORK_CONFIG_BASE 0x2000000
// Note that these are offsets enumeration metadata "configuration_address".
#define REG_DP_PACKET_SIZE 0x304
#define REG_DP_VIP_MASK 0x30C


#define REG_SENSOR_CONFIG_BASE 0x0
// // DMA descriptor registers.
#define REG_DP_QP 0x1000
#define REG_DP_RKEY 0x1004
// // these are all page addresses; the actual byte address in the
// // packet will be this page address * 128.
#define REG_DP_ADDRESS_0 0x1008
#define REG_DP_ADDRESS_1 0x100C
#define REG_DP_ADDRESS_2 0x1010
#define REG_DP_ADDRESS_3 0x1014

// this is in bytes
#define REG_DP_BUFFER_LENGTH 0x1018 

// each bit enables a buffer
#define REG_DP_BUFFER_MASK 0x101C
#define REG_DP_HOST_MAC_LOW 0x1020
#define REG_DP_HOST_MAC_HIGH 0x1024
#define REG_DP_HOST_IP 0x1028
#define REG_DP_HOST_UDP_PORT 0x102C


#define IBV_OPCODE_UC_RDMA_WRITE_ONLY    0x2A
#define IBV_OPCODE_UC_RDMA_WRITE_ONLY_WITH_IMMEDIATE    0x2B

#define ntohll(x) __builtin_bswap64(x)
#define htonll(x) __builtin_bswap64(x)

#define member_size(type, member) (sizeof( ((type *)0)->member ))

#define REG_BASE    0x80
typedef struct __attribute__((packed)) {
    uint32_t fpga_version;
    uint32_t fpga_date;
} hololink_base_registers_t;
hololink_base_registers_t hololink_base_reg = {
    .fpga_date = CPNX_VERSION,
    .fpga_version = CPNX_VERSION
};


#define REG_PTP     0x100
typedef struct __attribute__((packed)) {
    uint32_t _unused;
    uint32_t control;
    uint32_t _unusued2;
    uint32_t delay_asymmetry;
    uint32_t dpll_cfg1;
    uint32_t dpll_cfg2;
    uint32_t delay_avg_factor;
    uint8_t _unused3[100];
    uint32_t sync_ts_0;
    uint32_t _unused4;
    uint32_t sync_stat;
    uint32_t ofm;
} hololink_ptp_registers_t;
hololink_ptp_registers_t hololink_ptp_reg;


#define REG_VSYNC   0x70000000
typedef struct __attribute__((packed)) {
    uint32_t control;
    uint32_t frequency;
    uint32_t delay;
    uint32_t start;
    uint32_t exposure;
    uint32_t gpio;
} hololink_vsync_registers_t;
hololink_vsync_registers_t hololink_vsync_reg;

#define REG_EVENTS    0x200
typedef struct __attribute__((packed)) {
    uint32_t control;
    uint32_t rising;
    uint32_t falling;
    uint32_t clear;
    uint32_t host_mac_addr_lo;
    uint32_t host_mac_addr_hi;
    uint32_t host_ip_addr;
    uint32_t host_udp_port;
    uint32_t fpga_udp_port;
    uint32_t apb_interrupt_en;
    uint32_t apb_timeout;
    uint32_t sw_event;
    uint32_t stat;
} hololink_event_registers_t;
hololink_event_registers_t hololink_event_reg;

typedef struct __attribute__((packed)) {
    uint32_t size;
    uint32_t reserved;
    uint32_t vip_mask;
} hololink_dp_packet_config_t;


typedef struct __attribute__((packed)) {
    uint32_t something_else;
    uint32_t size;
    uint32_t udp_port;
    uint32_t vp_mask;
} hololink_dp_config_t;


typedef struct __attribute__((packed)) {
    uint32_t qp;
    uint32_t rkey;
    uint32_t address_0;
    uint32_t address_1;
    uint32_t address_2;
    uint32_t address_3;
    uint32_t buffer_length;
    uint32_t buffer_mask;
    uint32_t host_mac_low;
    uint32_t host_mac_high;
    uint32_t host_ip;
    uint32_t host_udp_port;
} hololink_vp_config_t;

typedef struct __attribute__((packed)) {
    uint32_t control;
    uint32_t bus_enable;
    uint32_t num_bytes;
    uint32_t spi_mode;
    uint32_t num_cmd_bytes;
    uint8_t unused[108];
    uint32_t status;

} hololink_spi_peripheral_t;
hololink_spi_peripheral_t hololink_spi_peripheral;

uint8_t spi_data_buffer[256];

// hololink_dp_packet_config_t hololink_dp_packet_config; // todo: remove

hololink_dp_config_t hololink_dp_config;
hololink_vp_config_t hololink_vp_config;


typedef struct __attribute__((packed)) {
uint8_t command;
uint8_t flags;
uint16_t sequence;
uint8_t reserved[2];
uint32_t address;
uint32_t data;
uint16_t latched_sequence;
} hololink_op_rd_wr_t;



static inline void hololink_packet_hton(rocev2_packet* packet)
{
    packet->pkey = htons(packet->pkey);
    packet->qp_becn = htonl(packet->qp_becn);
    packet->psn_ack = htonl(packet->psn_ack);
    packet->address = htonll(packet->address);
    packet->rkey = htonl(packet->rkey);
    packet->size = htonl(packet->size);
    // packet->crc32 = htonl(packet->crc32); // we do this manually after iCRC calculation
}

static inline void hololink_op_rd_wr_hton(hololink_op_rd_wr_t* op)
{
    op->sequence = htons(op->sequence);
    op->address = htonl(op->address);
    op->data = htonl(op->data);
    op->latched_sequence = htons(op->latched_sequence);
}

static inline void hololink_op_rd_wr_ntoh(hololink_op_rd_wr_t* op)
{
    op->sequence = ntohs(op->sequence);
    op->address = ntohl(op->address);
    op->data = ntohl(op->data);
    op->latched_sequence = ntohs(op->latched_sequence);
}


/**
 * @brief Serialize vendor info in v2 format
 * Format: tag (1) | tag_length (1) | vendor_id (4 BE) | data_plane (1) | enum_version (1) |
 *         board_id_lo (1) | board_id_hi (1) | uuid (16) | Reserved (4) | serial_num (7) | 
 *         hsb_ip_version (2 LE) 
 * Total: 2 + 37 = 39 bytes
 */
static uint32_t serialize_vendor_info(uint8_t* buffer, uint32_t max_size)
{
    uint32_t offset = 0;
    
    if (max_size < 39) {
        PRINTF("ERROR: Buffer too small for vendor info\r\n");
        return 0;
    }  // Need at least 39 bytes (2 header + 37 data)
        
    // Tag and length
    buffer[offset++] = HOLOLINK_VENDOR_TAG;           // 0xE0
    buffer[offset++] = HOLOLINK_VENDOR_TAG_LENGTH;    // 37 (length of data that follows)

    // Vendor ID (4 bytes) - "NVDA" = 0x4E564441
    uint32_t vendor_id = htonl(HOLOLINK_VENDOR_ID); // Host expects BE
    memcpy(&buffer[offset], &vendor_id, sizeof(vendor_id));
    offset += 4;       
    
    // Data plane (1 byte)
    buffer[offset++] = 0;  // data_plane

    // Enum version (1 byte)
    buffer[offset++] = HOLOLINK_ENUM_VERSION;  // 0x02

    // Board ID (2 bytes: lo, hi)
    uint16_t board_id = HOLOLINK_LITE_BOARD_ID;
    buffer[offset++] = board_id & 0xFF;        // board_id_lo
    buffer[offset++] = (board_id >> 8) & 0xFF; // board_id_hi

    // UUID (16 bytes) - using MAC address padded with zeros
    extern struct netif netif;
    memcpy(&buffer[offset], netif.hwaddr, 6);
    memset(&buffer[offset + 6], 0, 10);  // Pad remaining 10 bytes
    offset += 16;
    
    // RESERVED (4 bytes)
    buffer[offset++] = 0;
    buffer[offset++] = 0;
    buffer[offset++] = 0;
    buffer[offset++] = 0;
    
    // Serial number (7 bytes) - all ASCII '0' characters
    char serial_num[7] = "000000";
    memcpy(&buffer[offset], serial_num, 7);
    offset += 7;

    // HSB IP version (2 bytes, little endian)
    uint16_t hsb_ip_version = CPNX_VERSION;
    buffer[offset++] = hsb_ip_version & 0xFF;
    buffer[offset++] = (hsb_ip_version >> 8) & 0xFF;
    
    return offset;    
}

typedef struct {
    uintptr_t base_addr;
    size_t size;
    void* reg_struct; // Pointer to base of mapped registers
} peripheral_t;

#define MAX_PERIPHERALS 10

peripheral_t peripherals[MAX_PERIPHERALS] = {
    {REG_BASE, sizeof(hololink_base_registers_t), (void*)&hololink_base_reg},
    {REG_PTP, sizeof(hololink_ptp_registers_t), (void*)&hololink_ptp_reg},
    {REG_EVENTS, sizeof(hololink_event_registers_t), (void*)&hololink_event_reg},
    {REG_CLNX_SPI_CTRL, sizeof(hololink_spi_peripheral_t), (void*)&hololink_spi_peripheral},
    {REG_CLNX_SPI_BUF, sizeof(spi_data_buffer), (void*)spi_data_buffer},
    {REG_DP_CONFIG_0, sizeof(hololink_dp_config_t), (void*)&hololink_dp_config},
    {REG_VP_CONFIG_0, sizeof(hololink_vp_config_t), (void*)&hololink_vp_config},
    {REG_VSYNC, sizeof(hololink_vsync_registers_t), (void*)&hololink_vsync_reg}

};


void hololink_enumerator_task(void* arg);

TaskHandle_t HololinkEnumeratorTaskHandle;

// Find peripheral containing given address
peripheral_t* _find_peripheral(uintptr_t addr) {
    for (int i = 0; i < MAX_PERIPHERALS; i++) {
        if (addr >= peripherals[i].base_addr &&
            addr < peripherals[i].base_addr + peripherals[i].size) {
            return &peripherals[i];
        }
    }
    return NULL;
}


void* _translate_address(uintptr_t addr)
{
    peripheral_t* periph = _find_peripheral(addr);
    if(periph == NULL)
    {
        PRINTF("peripheral not found!");
        return NULL;
    }

    // translate to peripheral's base offset
    size_t offset = addr - periph->base_addr;

    // apply offset to actual memory location
    return (void*)((uint8_t*)periph->reg_struct + offset);
}

void read_block_cmd(hololink_client_t* client, uint8_t* cmd, size_t size)
{
    hololink_op_rd_wr_t* op = (hololink_op_rd_wr_t*)cmd;
    // op->sequence = ntohs(op->sequence);
    
    PRINTF("Requested block read...");
    
    uint32_t* payload_base = (uint32_t*)(cmd + 6);

    int count = (size - 6) / 8;
    for(int i = 0; i<count; i++)
    {
        uint32_t address = ntohl(payload_base[2*i]);
        PRINTF("0x%04x = 0x%04x\r\n", address, payload_base[2*i+1]);

        uint32_t* reg = _translate_address(address);
        payload_base[2*i+1] = htonl(*reg);
    }

    PRINTF("Returning data\r\n");
}

void read_word_cmd(hololink_client_t* client, uint8_t* cmd)
{
    hololink_op_rd_wr_t* op = (hololink_op_rd_wr_t*)cmd;
    hololink_op_rd_wr_ntoh(op);
    PRINTF("Requested read of word at address 0x%04x\r\n", op->address);

    uint32_t* reg = _translate_address(op->address);
    op->data = *reg;

    // SPI hack.... if we're reading the SPI status register, we have to reset it
    if(op->address == REG_CLNX_SPI_CTRL + SPI_REG_STATUS_OFFSET)
    {
        if(hololink_spi_peripheral.status & SPI_DONE)
        {
            hololink_spi_peripheral.status = 0;
        }
    }
    
    PRINTF("Returning data 0x%04x\r\n", op->data);
    hololink_op_rd_wr_hton(op);
}

void update_from_config(hololink_client_t* client)
{
    if(hololink_dp_config.vp_mask == 1 && client->streaming_enabled == false)
    {
        PRINTF("\r\n\r\n\r\nStart streaming to port %d\r\n\r\n\r\n", hololink_vp_config.host_udp_port);
        client->host_port = hololink_vp_config.host_udp_port;
        client->streaming_enabled = true;
    } else if(hololink_dp_config.vp_mask == 0 && client->streaming_enabled == true) {
        PRINTF("\r\n\r\n\r\nStop streaming\r\n\r\n\r\n");
        client->streaming_enabled = false;
    }
    
    // pretend that SPI transactions succeeded
    if(hololink_spi_peripheral.control == SPI_START)
    {
        hololink_spi_peripheral.control = 0;
        hololink_spi_peripheral.status = SPI_DONE;
    }
        
}

void write_block_cmd(hololink_client_t* client, uint8_t* cmd, size_t size)
{
    hololink_op_rd_wr_t* op = (hololink_op_rd_wr_t*)cmd;

    // op->sequence = ntohs(op->sequence);

    PRINTF("Requested block write...");
    
    uint32_t* payload_base = (uint32_t*)(cmd + 6);

    int count = (size - 6) / 8;
    for(int i = 0; i<count; i++)
    {
        // our caller doesn't automatically call ntoh() methods for block read/write
        uint32_t address = ntohl(payload_base[2*i]);
        uint32_t val = ntohl(payload_base[2*i+1]);
        PRINTF("0x%04x = 0x%04x\r\n", address, val);

        uint32_t* reg = _translate_address(address);
        *reg = val;
    }
    update_from_config(client);
}

void write_word_cmd(hololink_client_t* client, uint8_t* cmd)
{
    hololink_op_rd_wr_t* op = (hololink_op_rd_wr_t*)cmd;
    hololink_op_rd_wr_ntoh(op);
    PRINTF("Requested write of word at address 0x%04x\r\n", op->address);
    PRINTF("Data: 0x%04x\r\n", op->data);

    uint32_t* reg = _translate_address(op->address);
    *reg = op->data;

    update_from_config(client);
    hololink_op_rd_wr_hton(op);
}

void process_packet(hololink_client_t* client, uint8_t* packet, size_t size)
{
    hololink_op_rd_wr_t* op = (hololink_op_rd_wr_t*)packet;
    
    PRINTF("Received command 0x%02x\r\n  sequence 0x%02x\r\n  address 0x%04x\r\n  data 0x%04x\r\n", op->command, op->sequence, op->address, op->data);
    switch(op->command)
    {
        case CMD_RD_DWORD:
            read_word_cmd(client, packet);
            break;
        case CMD_RD_BLOCK:
            read_block_cmd(client, packet, size);
            break;
        case CMD_WR_DWORD:
            write_word_cmd(client, packet);
            break;
        case CMD_WR_BLOCK:
            write_block_cmd(client, packet, size);
            break;

        default:
            PRINTF("Unknown command 0x%02x\r\n", op->command);
            break;
    }
    PRINTF("Sending command 0x%02x\r\n  sequence 0x%04x\r\n  address 0x%04x\r\n  data 0x%04x\r\n", op->command, op->sequence, op->address, op->data);
    
}

void hololink_init(hololink_client_t* client)
{
    // create a UDP socket using netcon
    client->enumerator = netconn_new(NETCONN_UDP);
    if(client->enumerator == NULL)
    {
        PRINTF("Failed to create hololink enumerator\r\n");
        return;
    }

    if(netconn_bind(client->enumerator, NULL, HOLOLINK_BOOTP_REQUEST_PORT) != ERR_OK)
    {
        PRINTF("Failed to bind hololink enumerator\r\n");
        return;
    }

    client->control = netconn_new(NETCONN_UDP);
    if(client->control == NULL)
    {
        PRINTF("Failed to create hololink control\r\n");
        return;
    }

    if(netconn_bind(client->control, NULL, HOLOLINK_CONTROL_PORT) != ERR_OK)
    {
        PRINTF("Failed to bind hololink control\r\n");
        return;
    }

    client->data = netconn_new(NETCONN_UDP);
    if(client->data == NULL)
    {
        PRINTF("Failed to create hololink data\r\n");
        return;
    }
    if(netconn_bind(client->data, 0, 0) != ERR_OK)
    {
        PRINTF("Failed to bind hololink data\r\n");
        return;
    }
    
}


/**
 * @brief Convert enumeration packet v2 to network byte order
 * Note: vend field contains vendor data and should NOT be swapped
 */
static inline void hololink_bootp_v2_hton(enumeration_packet_v2_t* packet)
{
    packet->transaction_id = htonl(packet->transaction_id);
    packet->seconds = htons(packet->seconds);
    packet->flags = htons(packet->flags);
    packet->client_ip_address = htonl(packet->client_ip_address);
    packet->your_ip_address = htonl(packet->your_ip_address);
    packet->server_ip_address = htonl(packet->server_ip_address);
    packet->gateway_ip_address = htonl(packet->gateway_ip_address);
}

/**
 * @brief Send enumeration packet v2
 * Builds and broadcasts a BOOTP-style enumeration packet with vendor info
 */
void hololink_send_enumeration_packet(hololink_client_t* client)
{
    extern struct netif netif;
    
    if(netif.ip_addr.addr == 0)
    {
        PRINTF("no IP yet; returning\r\n");
        return;
    }
    
    // Build v2 enumeration packet - initialize all fields to zero
    enumeration_packet_v2_t packet = {0};
    
    // BOOTP header fields
    packet.op = 1; // BOOTREQUEST
    packet.hardware_type = 1; // Ethernet
    packet.hardware_address_length = 6;
    packet.hops = 0;
    packet.transaction_id = 0;
    packet.seconds = 0;
    packet.flags = 0;
    packet.client_ip_address = 0;
    packet.your_ip_address = netif.ip_addr.addr;
    packet.server_ip_address = 0;
    packet.gateway_ip_address = 0;
    
    // Set MAC address
    memcpy(packet.hardware_address, netif.hwaddr, 6);
    
    // Serialize vendor info into vend field
    serialize_vendor_info(packet.vend, BOOTP_VEND_SIZE);
    
    // Copy to client buffer
    memcpy(client->enumeration_packet, &packet, sizeof(packet));
    
    // Convert to network byte order
    hololink_bootp_v2_hton((enumeration_packet_v2_t*)client->enumeration_packet);
    
    // Send broadcast
    ip_addr_t broadcast_ip;
    IP4_ADDR(&broadcast_ip, 255, 255, 255, 255);

    struct netbuf* buffer = netbuf_new();
    netbuf_ref(buffer, client->enumeration_packet, sizeof(enumeration_packet_v2_t));
    netconn_sendto(client->enumerator, buffer, &broadcast_ip, HOLOLINK_BOOTP_REQUEST_PORT);
    netbuf_delete(buffer);
}


void hololink_enumerator_task(void* arg)
{
  PRINTF("*** ENUMERATOR TASK STARTED ***\r\n");
  hololink_client_t* hololink_client = (hololink_client_t* )arg;
   while(1)
  {
    hololink_send_enumeration_packet(hololink_client);
    vTaskDelay(1000);
  }
}

/**
 * @brief Sends a packet to the host.
 * 
 * @param hololink_client The hololink client
 * @param data The data to send
 * @param count The number of bytes to send
 * @param dst_offset The offset address (used to put "frames" in alternate slots)
 * @param notify Whether to notify the host (e.g., process the packet in Holoscan)
 */
int hololink_send(hololink_client_t* hololink_client, uint8_t* data, size_t count, uint32_t dst_offset, bool notify)
{
    if(!hololink_client->streaming_enabled)
    {
        hololink_client->packet_count = 0;        
        return -1;        
    }
    
    extern struct netif netif;

    // shortcut accessors for the data packet
    data_packet* packet = &hololink_client->packet;
    struct ip_hdr* iphdr = &packet->iphdr;
    struct udp_hdr* udphdr = &packet->udphdr;
    rocev2_packet* rocev2 = &packet->data;

    // copy the packet into a new lwip pbuf
    uint16_t total_size = sizeof(data_packet);

    // should we wake up the host? (e.g., process the packet in Holoscan)
    rocev2->op_code = notify ? IBV_OPCODE_UC_RDMA_WRITE_ONLY_WITH_IMMEDIATE : IBV_OPCODE_UC_RDMA_WRITE_ONLY;
    // hololink_client->packet.flags = 0x80; // solicited event = true;
    rocev2->flags = 0x00; // solicited event = false;
    rocev2->pkey = 0xffff;
    // set flags to 1s for invariant CRC calculation
    rocev2->qp_becn = 0xFF << 24 | hololink_vp_config.qp;
    rocev2->rkey = hololink_vp_config.rkey;
    rocev2->address = dst_offset;
    rocev2->psn_ack = (hololink_client->packet_count) & 0xffffff; // 24 bits
    rocev2->imm_data = 0;
    rocev2->size = member_size(rocev2_packet, payload);

    memcpy(rocev2->payload, data, count);

    hololink_packet_hton(rocev2);
    // Build the UDP header
    udphdr->src = lwip_htons(hololink_client->data->pcb.udp->local_port);
    udphdr->dest = lwip_htons(hololink_client->host_port);
    uint16_t udp_length = sizeof(struct udp_hdr) + sizeof(rocev2_packet);
    udphdr->len = lwip_htons(udp_length);
    // udphdr->chksum = 0; don't do this here, as we're going to overwrite to 0xFFFF for the invariant CRC calculation

    // build the IP header
    IPH_VHL_SET(iphdr, 4, IP_HLEN / 4);
    IPH_LEN_SET(iphdr, lwip_htons(sizeof(data_packet)));
    IPH_OFFSET_SET(iphdr, htons(IP_DF));
    IPH_ID_SET(iphdr, lwip_htons(hololink_client->ip_id++));        
    IPH_PROTO_SET(iphdr, IP_PROTO_UDP);
    ip4_addr_copy(iphdr->src, netif.ip_addr);
    ip4_addr_copy(iphdr->dest, hololink_client->host_ip);

    // fix up the fields for Invariant CRC calculation
    IPH_TOS_SET(iphdr, 0xFF);
    IPH_TTL_SET(iphdr, 0xFF);
    IPH_CHKSUM_SET(iphdr, 0xFFFF);
    udphdr->chksum = 0xFFFF;

    // calculate the Invariant CRC
    // subtract 4 bytes where the CRC will go
    crc32_ctx_t crc_ctx;
    crc32_init(&crc_ctx);
    uint8_t padding[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    crc32_update(&crc_ctx, padding, sizeof(padding));
    crc32_update(&crc_ctx, (uint8_t*)packet, sizeof(data_packet)-4);
    uint32_t crc = crc32_get(&crc_ctx);
    //PRINTF("Invariant CRC: 0x%08x\r\n", crc);
    rocev2->crc32 = crc;
    // rocev2->crc32 = crc32_swap_bytes(crc);


    // OK, now set the fields to their correct values 
    // careful! things are now in network byte order
    rocev2->qp_becn = htonl(hololink_vp_config.qp);
    IPH_TOS_SET(iphdr, 0x00);
    IPH_TTL_SET(iphdr, 64);
    IPH_CHKSUM_SET(iphdr, 0);
    
    IPH_CHKSUM_SET(iphdr, inet_chksum(iphdr, IP_HLEN)); //Calculate IP checksum

    /* in UDP, 0 checksum means 'no checksum' */
    udphdr->chksum = 0x0000;   
   
    // LOCK the lwIP core before calling netif functions
    LOCK_TCPIP_CORE();

    struct pbuf *raw_packet = pbuf_alloc(PBUF_LINK, total_size, PBUF_RAM);
    pbuf_take(raw_packet, (uint8_t*)packet, total_size);
    netif.output(&netif, raw_packet, &hololink_client->host_ip);
    pbuf_free(raw_packet);
    
    // UNLOCK the lwIP core
    UNLOCK_TCPIP_CORE();

    hololink_client->packet_count++;
    return 0;
}


void hololink_task(void* arg)
{
    PRINTF("*** HOLOKINK TASK STARTED ***\r\n");  
    hololink_client_t* hololink_client = (hololink_client_t*)arg;
    hololink_init(hololink_client);
    
    xTaskCreate(hololink_enumerator_task, "HololinkEnumerator", 1024, hololink_client, tskIDLE_PRIORITY + 1, &HololinkEnumeratorTaskHandle);


    int err;
    struct netbuf *inbuf = NULL;
    uint8_t *inbuf_ptr = NULL;
    uint16_t size_inbuf = 0;
    struct netbuf *outbuf = netbuf_new();
    while ((err = netconn_recv(hololink_client->control, &inbuf)) == ERR_OK)
    {
        PRINTF("Hololink Control packet received from %s, port %d\r\n", ipaddr_ntoa(&inbuf->addr), inbuf->port);
        netbuf_data(inbuf, (void**)&inbuf_ptr, &size_inbuf);
        memcpy(hololink_client->control_recv_buf, (void*)inbuf_ptr, size_inbuf);
        process_packet(hololink_client, hololink_client->control_recv_buf, size_inbuf);


        // uint8_t *outbuf_ptr = netbuf_alloc(outbuf, sizeof(hololink_op_rd_wr_t));
        outbuf->addr = inbuf->addr;
        outbuf->port = inbuf->port;
        hololink_client->host_ip = inbuf->addr;
        // memcpy(outbuf_ptr, hololink_client.control_recv_buf, sizeof(hololink_op_rd_wr_t));
        netbuf_ref(outbuf, hololink_client->control_recv_buf, sizeof(hololink_op_rd_wr_t));
        netconn_send( hololink_client->control, 
                       outbuf);
        netbuf_delete(inbuf);
    }
    netbuf_delete(outbuf);

}

