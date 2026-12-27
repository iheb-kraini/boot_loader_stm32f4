/*
 * xmode.h
 *
 *  Created on: Dec 14, 2026
 *      Author: Iheb
 */

#ifndef INC_XMODE_H_
#define INC_XMODE_H_
#include <stdint.h>
#include "stm32f4xx_hal.h"

typedef struct {
	uint8_t type;
	uint8_t packetNum;
	uint8_t packetNumInv;
	uint8_t data[1024]; //data buffer max size is 1024
	uint16_t dataLen;
	uint16_t crc;
} xmode_packet_t;

enum xmode_type{
	SOH    = 0x01, /* Start of Header (128-byte data block) */
	STX    = 0x02, /* Start of Text (1024-byte block, XMODEM-1K) */
	EOT    = 0x04, /* End of Transmission */
	ACK    = 0x06, /* Acknowledge */
	NAK    = 0x15, /* Negative Acknowledge (also starts checksum mode) */
	ETB    = 0x17, /* End of Transmission Block */
	CAN    = 0x18, /* Cancel Transfer */
};

/*
 * @brief calculate crc from the data recived
 */
uint16_t xmodem_crc16(xmode_packet_t packet);

HAL_StatusTypeDef xmodem_recive(UART_HandleTypeDef *huart,xmode_packet_t *packet_out);

uint8_t xmode_flash(UART_HandleTypeDef *huart,uint8_t slot,uint8_t app_version);

#endif /* INC_XMODE_H_ */
