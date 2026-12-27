/*
 * appHeader.h
 *
 *  Created on: Dec 22, 2026
 *      Author: Iheb
 */

#ifndef INC_APPHEADER_H_
#define INC_APPHEADER_H_
#include <stdint.h>

#define HEADER_MAGIC_START 0xA5C3F00D
#define SLOT_COMMIT_MAGIC 0xC0D145EB   //4 byte = 4*8 bit = 32 bit
#define SECTOR_SIZE 0X4000 //16kb
#define SLOT_SECTOR_1_ADD 0x08008000
#define SLOT_SECTOR_2_ADD 0x0800C000
#define REC_COUNT (SECTOR_SIZE / sizeof(slot_rec_t))
static const uint8_t PUBLIC_KEY[32] = {
    0xc6, 0x15, 0x43, 0x1f, 0x1e, 0xb9, 0x05, 0x7a,
    0x7a, 0x90, 0x15, 0x1a, 0xd6, 0x29, 0xd8, 0xe5,
    0xaf, 0xae, 0xf7, 0x95, 0x21, 0x10, 0x6c, 0xab,
    0x67, 0xc9, 0xcd, 0x05, 0xef, 0x09, 0x23, 0xb6
};

typedef struct {
	uint32_t magic_start;
	uint32_t size; // size of app only
	uint8_t version;
	uint8_t signature[64];
} app_header_t;

uint8_t isHeaderValid( app_header_t *h);



typedef struct {
    uint32_t seq;    // increments on every write
    uint32_t slot;   // 0 = A, 1 = B
    uint32_t commit; // magic, written LAST
} slot_rec_t; //3*4 = 12byte

uint8_t isSlotValid(const slot_rec_t *slot);

uint8_t saveSlot(const slot_rec_t *slot,uint32_t add);

 slot_rec_t *find_latest(void);

#endif /* INC_APPHEADER_H_ */
