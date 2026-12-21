/*
 * constent.h
 *
 *  Created on: Dec 21, 2026
 *      Author: Iheb
 */

#ifndef INC_CONSTANT_H_
#define INC_CONSTANT_H_
#include <stdint.h>

#define APP_START  0x08008000U
#define APP_END    0x08020000U            // first address after sector 4
#define APP_HEADER_SECTION_SIZE   (APP_END - APP_START)  // 0x18000 = 96 KB
#define APP_SIZE (HEADER_START -APP_START)
#define HEADER_SIZE 128
#define HEADER_START (APP_END - HEADER_SIZE)
#define HEADER_MAGIC_START 0xA5C3F00D


static const uint8_t PUBLIC_KEY[32] = {
    0xc6, 0x15, 0x43, 0x1f, 0x1e, 0xb9, 0x05, 0x7a,
    0x7a, 0x90, 0x15, 0x1a, 0xd6, 0x29, 0xd8, 0xe5,
    0xaf, 0xae, 0xf7, 0x95, 0x21, 0x10, 0x6c, 0xab,
    0x67, 0xc9, 0xcd, 0x05, 0xef, 0x09, 0x23, 0xb6
};

#endif /* INC_CONSTANT_H_ */
