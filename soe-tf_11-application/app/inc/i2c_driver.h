/*
 * Copyright (c) 2026 Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * @author : Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>
 */

#ifndef I2C_DRIVER_H_
#define I2C_DRIVER_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

/********************** macros ***********************************************/
#define I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT	4u
#define I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE	32u
#define I2C_DRIVER_VARIABLE_RX_MAX_LENGTH	UINT16_MAX

/********************** typedef **********************************************/
typedef enum
{
	I2C_DRIVER_STATUS_OK = 0,
	I2C_DRIVER_STATUS_ERROR,
	I2C_DRIVER_STATUS_BUSY,
	I2C_DRIVER_STATUS_TIMEOUT,
	I2C_DRIVER_STATUS_INVALID_ARGUMENT,
	I2C_DRIVER_STATUS_QUEUE_ERROR,
	I2C_DRIVER_STATUS_MEMORY_POOL_ERROR,
	I2C_DRIVER_STATUS_BUFFER_TOO_LARGE,
	I2C_DRIVER_STATUS_NOTIFICATION_ERROR
} i2c_driver_status_t;

typedef enum
{
	I2C_DRIVER_OPERATION_TRANSMIT = 0,
	I2C_DRIVER_OPERATION_RECEIVE,
	I2C_DRIVER_OPERATION_MEMORY_READ
} i2c_driver_operation_t;

typedef struct
{
	i2c_driver_operation_t operation;
	uint8_t device_address;
	uint16_t memory_address;
	uint8_t *p_data;
	uint16_t length;
	uint32_t transfer_timeout;
	TaskHandle_t requester;
} i2c_driver_request_t;

/********************** external data declaration ****************************/
extern uint32_t g_i2c_driver_pool_take_cnt;
extern uint32_t g_i2c_driver_pool_release_cnt;
extern uint32_t g_i2c_driver_pool_error_cnt;
extern uint32_t g_i2c_driver_pool_peak_used;
extern volatile uint32_t g_i2c_driver_async_pending_cnt;

/********************** external functions declaration ***********************/
extern BaseType_t i2c_driver_memory_pool_init(void);

extern i2c_driver_status_t i2c_driver_memory_pool_acquire(uint8_t **pp_buffer,
														 TickType_t timeout);

extern BaseType_t i2c_driver_memory_pool_release(uint8_t *p_buffer);

extern i2c_driver_status_t i2c_driver_transmit(uint8_t device_address,
											const uint8_t *p_data,
											uint16_t length,
											uint32_t transfer_timeout,
											TickType_t queue_timeout);

extern i2c_driver_status_t i2c_driver_receive(uint8_t device_address,
										   uint8_t *p_data,
										   uint16_t length,
										   uint32_t transfer_timeout,
										   TickType_t queue_timeout);

extern i2c_driver_status_t i2c_driver_memory_read(uint8_t device_address,
											  uint16_t memory_address,
											  uint8_t *p_data,
											  uint16_t length,
											  uint32_t transfer_timeout,
											  TickType_t queue_timeout);

extern i2c_driver_status_t i2c_driver_receive_async(uint8_t device_address,
												 uint8_t *p_buffer,
												 uint16_t length,
												 uint32_t transfer_timeout,
												 TickType_t queue_timeout);

extern i2c_driver_status_t i2c_driver_wait_idle(TickType_t timeout);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* I2C_DRIVER_H_ */

/********************** end of file ******************************************/
