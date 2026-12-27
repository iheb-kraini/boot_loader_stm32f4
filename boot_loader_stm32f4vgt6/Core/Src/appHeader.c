/*
 * appHeader.c
 *
 *  Created on: Dec 22, 2026
 *      Author: Iheb
 */

#include "appHeader.h"
#include <stdint.h>
#include "constant.h"
#include <stddef.h>
#include <stm32f4xx_hal.h>

uint8_t isHeaderValid( app_header_t *h){
	return h->magic_start == HEADER_MAGIC_START && h->size <= MAX_APP_SIZE;
}

uint8_t isSlotValid(const slot_rec_t *slot){
	return slot->commit == SLOT_COMMIT_MAGIC && slot->slot <= 1;
}

 slot_rec_t *find_latest(void)
{
    const uint32_t base[2] = { SLOT_SECTOR_1_ADD, SLOT_SECTOR_2_ADD };
    const slot_rec_t *best = NULL;

    for (int s = 0; s < 2; s++) {
        const slot_rec_t *r = (const slot_rec_t *)base[s];
        for (uint32_t i = 0; i < REC_COUNT; i++) {
            if (isSlotValid(&r[i]) && (!best || r[i].seq > best->seq))
                best = &r[i];
        }
    }
    return best;   // NULL = nothing yet, erase both sectors then use slot A
}

uint8_t saveSlot(const slot_rec_t *slot,uint32_t add){
	HAL_StatusTypeDef res = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, add, slot->seq);
	if (res != HAL_OK)
		return 1;
	 res = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, add+4, slot->slot);
	if (res != HAL_OK)
		return 1;
	 res = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, add+8, slot->commit);
	if (res != HAL_OK)
		return 1;
	return 0;
}




