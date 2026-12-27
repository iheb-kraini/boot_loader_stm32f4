/*
 * xmode.c
 *
 *  Created on: Dec 14, 2026
 *      Author: Iheb
 */
#include <constant.h>
#include "xmode.h"
#include <string.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "appHeader.h"
#define reciveTimout 1000


uint16_t xmodem_crc16(xmode_packet_t packet) {
    uint16_t crc = 0x0000;

    for (size_t i = 0; i < packet.dataLen; i++) {
        crc ^= ((uint16_t)packet.data[i] << 8);

        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}


HAL_StatusTypeDef xmodem_recive(UART_HandleTypeDef *huart,xmode_packet_t *packet_out){
	// 1 type ,1 paketNb,1 packetNbInv,1024 data,2 CRC = 1029
	HAL_StatusTypeDef res = HAL_UART_Receive(huart, &packet_out->type, 1,reciveTimout);
	if (res != HAL_OK){
		return res;
	}
	if (packet_out->type == EOT){
		return HAL_OK;
	}
	 res = HAL_UART_Receive(huart, &packet_out->packetNum, 1,reciveTimout);
		if (res != HAL_OK){
			return res;
		}
	 res = HAL_UART_Receive(huart, &packet_out->packetNumInv, 1,reciveTimout);
			if (res != HAL_OK){
				return res;
			}
	switch (packet_out->type){
			case SOH:
				packet_out->dataLen =128;
				break;
			case STX:
				packet_out->dataLen =1024;
				break;
			default:
				packet_out->dataLen =0;
				break;

	}

	res = HAL_UART_Receive(huart, packet_out->data, packet_out->dataLen,reciveTimout);
	if (res != HAL_OK){
			return res;
	}


	uint8_t buff[2];
	res = HAL_UART_Receive(huart, buff, 2,reciveTimout);
	if (res != HAL_OK){
				return res;
	}
	packet_out->crc = ((uint16_t)buff[0] << 8) | buff[1];

	return res;
}


HAL_StatusTypeDef xmodem_send_ack(UART_HandleTypeDef *huart) {
	uint8_t msg = ACK;
    return HAL_UART_Transmit(huart, &msg, 1, 100);
}

HAL_StatusTypeDef xmodem_send_nak(UART_HandleTypeDef *huart) {
	uint8_t msg = NAK;
	  return HAL_UART_Transmit(huart, &msg, 1, 100);
}



uint8_t xmode_flash(UART_HandleTypeDef *huart,uint8_t slot,uint8_t app_version){
	uint8_t current_paketNum =0;
	xmode_packet_t packet;
	do{
		HAL_Delay(1000);
		HAL_StatusTypeDef res = HAL_UART_Transmit(huart, (uint8_t *)"C", 1, 100);
		if (res !=HAL_OK){
			return 1U;
		}
		res = xmodem_recive(huart, &packet);
		if (res != HAL_OK || packet.type!= SOH )
			continue;
		if (xmodem_crc16(packet)!=packet.crc){
			continue;
		}
		current_paketNum =packet.packetNum;

		app_header_t *header =(app_header_t *)packet.data;
		if (!isHeaderValid(header) || header->version <= app_version)
			return 1U;
		uint32_t sector = (slot ==0) ? FLASH_SECTOR_5 :FLASH_SECTOR_8 ;

		FLASH_EraseInitTypeDef EraseInit ={
				.TypeErase = FLASH_TYPEERASE_SECTORS,
				.Sector = sector,// or falsh sector num 8 in other slot
				.NbSectors =3U,
				.VoltageRange = FLASH_VOLTAGE_RANGE_3,
		};
		uint32_t sectorError =0;
		res = HAL_FLASHEx_Erase(&EraseInit, &sectorError);
		if (res != HAL_OK)
			return res;
		else break;
	} while (1);
	uint32_t address = (slot ==0)?APP_START_A: APP_START_B;
	uint8_t error_count =0;
	while (packet.type != EOT){
		if (xmodem_crc16(packet)!= packet.crc){
			xmodem_send_nak(huart);
			uint8_t error_count=0;
			HAL_StatusTypeDef res;
					do {
						 res = xmodem_recive(huart, &packet);
							if (res == HAL_ERROR ){
								return 1;
							}
					} while (res != HAL_OK && error_count++<5);
					if (error_count>=5){
								return 1;
					}
			continue;
		}
		for (uint32_t i = 0; i < packet.dataLen; i += 4) {
		    uint32_t word;
		    memcpy(&word, &packet.data[i], 4);

		    HAL_StatusTypeDef res =HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address + i, word);

		    if (res != HAL_OK){
		    	i--;
		    	if (++error_count>=10){
		    		return 1;
		    	}
		    	HAL_Delay(100 * error_count);
		    }
		    else
		    	error_count=0;

		}
		uint8_t error_counter =0;
		HAL_StatusTypeDef res;
		do{
			 res= xmodem_send_ack(huart);
			HAL_Delay(error_counter*500);
		} while (res != HAL_OK && error_count++<5);
		if (error_count>=5){
			return 1;
		}
		current_paketNum++;
		address+=packet.dataLen;
		error_count=0;
		do {
			 res = xmodem_recive(huart, &packet);
				if (res == HAL_ERROR ){
					return 1;
				}
		} while (res != HAL_OK && error_count++<5);
		if (error_count>=5){
					return 1;
				}
		error_counter =0;
		if (packet.packetNum == current_paketNum){
			continue;
		}
		else if (packet.packetNum == (current_paketNum-1) ){
			do{
			 res = xmodem_send_ack(huart);
				HAL_Delay(error_counter*500);
			}while (res != HAL_OK && error_count++<5);
		if (error_count>=5){
			return 1;
		}
		}
		else
			return 1;


	}
	xmodem_send_ack(huart);
	return 0U;
}
