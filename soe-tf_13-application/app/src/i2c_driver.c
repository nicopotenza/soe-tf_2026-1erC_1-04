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

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"
#include "cmsis_os.h"

#include <stdbool.h>
#include <string.h>

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "i2c_driver.h"

/********************** macros and definitions *******************************/
#define I2C_DRIVER_ADDRESS_MAX			0x7Fu
#define I2C_DRIVER_NOTIFY_CLEAR_ENTRY	0ul
#define I2C_DRIVER_NOTIFY_CLEAR_EXIT	UINT32_MAX

/********************** internal data declaration ****************************/
typedef struct
{
	uint8_t data[I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE];
} i2c_driver_memory_block_t;

/********************** internal functions declaration ***********************/
static bool i2c_driver_memory_pool_buffer_is_valid(const uint8_t *p_buffer);
static void i2c_driver_memory_pool_take_count_update(void);
static void i2c_driver_memory_pool_release_count_update(void);
static void i2c_driver_memory_pool_error_count_update(void);
static void i2c_driver_memory_pool_peak_update(void);

static i2c_driver_status_t i2c_driver_transfer_sync(i2c_driver_operation_t operation,
													uint8_t device_address,
													uint16_t memory_address,
													const uint8_t *p_tx_data,
													uint8_t *p_rx_data,
													uint16_t length,
													uint32_t transfer_timeout,
													TickType_t queue_timeout);

/********************** internal data definition *****************************/
static i2c_driver_memory_block_t i2c_driver_memory_pool[I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT];
static bool i2c_driver_memory_pool_initialized;

/********************** external data declaration ****************************/
uint32_t g_i2c_driver_pool_take_cnt;
uint32_t g_i2c_driver_pool_release_cnt;
uint32_t g_i2c_driver_pool_error_cnt;
uint32_t g_i2c_driver_pool_peak_used;
volatile uint32_t g_i2c_driver_async_pending_cnt;

/********************** external functions definition ************************/
BaseType_t i2c_driver_memory_pool_init(void)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint32_t index;
	uint8_t *p_buffer;

	if (NULL == h_queue_i2c_memory_pool)
	{
		return pdFAIL;
	}

	result = xQueueReset(h_queue_i2c_memory_pool);

	if (pdPASS != result)
	{
		return pdFAIL;
	}

	g_i2c_driver_pool_take_cnt = 0ul;
	g_i2c_driver_pool_release_cnt = 0ul;
	g_i2c_driver_pool_error_cnt = 0ul;
	g_i2c_driver_pool_peak_used = 0ul;
	g_i2c_driver_async_pending_cnt = 0ul;
	i2c_driver_memory_pool_initialized = false;

	for (index = 0ul; index < I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT; index++)
	{
		p_buffer = i2c_driver_memory_pool[index].data;
		result = xQueueSendToBack(h_queue_i2c_memory_pool, &p_buffer, 0u);

		if (pdPASS != result)
		{
			(void)xQueueReset(h_queue_i2c_memory_pool);
			return pdFAIL;
		}
	}

	i2c_driver_memory_pool_initialized = true;
	return pdPASS;
}

i2c_driver_status_t i2c_driver_memory_pool_acquire(uint8_t **pp_buffer,
													   TickType_t timeout)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint8_t *p_buffer;

	if ((NULL == pp_buffer) ||
		(NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	*pp_buffer = NULL;
	p_buffer = NULL;

	result = xQueueReceive(h_queue_i2c_memory_pool,
						   &p_buffer,
						   timeout);

	if ((pdPASS != result) || (NULL == p_buffer))
	{
		i2c_driver_memory_pool_error_count_update();
		return I2C_DRIVER_STATUS_MEMORY_POOL_ERROR;
	}

	i2c_driver_memory_pool_take_count_update();
	i2c_driver_memory_pool_peak_update();

	*pp_buffer = p_buffer;
	return I2C_DRIVER_STATUS_OK;
}

BaseType_t i2c_driver_memory_pool_release(uint8_t *p_buffer)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;

	if ((NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized) ||
		(false == i2c_driver_memory_pool_buffer_is_valid(p_buffer)))
	{
		i2c_driver_memory_pool_error_count_update();
		return pdFAIL;
	}

	result = xQueueSendToBack(h_queue_i2c_memory_pool, &p_buffer, 0u);

	if (pdPASS != result)
	{
		i2c_driver_memory_pool_error_count_update();
		return pdFAIL;
	}

	i2c_driver_memory_pool_release_count_update();
	return pdPASS;
}

i2c_driver_status_t i2c_driver_transmit(uint8_t device_address,
										const uint8_t *p_data,
										uint16_t length,
										uint32_t transfer_timeout,
										TickType_t queue_timeout)
{
	return i2c_driver_transfer_sync(I2C_DRIVER_OPERATION_TRANSMIT,
									device_address,
									0u,
									p_data,
									NULL,
									length,
									transfer_timeout,
									queue_timeout);
}

i2c_driver_status_t i2c_driver_receive(uint8_t device_address,
									   uint8_t *p_data,
									   uint16_t length,
									   uint32_t transfer_timeout,
									   TickType_t queue_timeout)
{
	return i2c_driver_transfer_sync(I2C_DRIVER_OPERATION_RECEIVE,
									device_address,
									0u,
									NULL,
									p_data,
									length,
									transfer_timeout,
									queue_timeout);
}

i2c_driver_status_t i2c_driver_memory_read(uint8_t device_address,
										  uint16_t memory_address,
										  uint8_t *p_data,
										  uint16_t length,
										  uint32_t transfer_timeout,
										  TickType_t queue_timeout)
{
	return i2c_driver_transfer_sync(I2C_DRIVER_OPERATION_MEMORY_READ,
									device_address,
									memory_address,
									NULL,
									p_data,
									length,
									transfer_timeout,
									queue_timeout);
}

i2c_driver_status_t i2c_driver_receive_async(uint8_t device_address,
											 uint8_t *p_buffer,
											 uint16_t length,
											 uint32_t transfer_timeout,
											 TickType_t queue_timeout)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	i2c_driver_request_t request;

	if ((NULL == h_queue_i2c_driver) ||
		(NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized) ||
		(false == i2c_driver_memory_pool_buffer_is_valid(p_buffer)) ||
		(0u == length) ||
		(0ul == transfer_timeout) ||
		(device_address > I2C_DRIVER_ADDRESS_MAX))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	if (length > I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE)
	{
		return I2C_DRIVER_STATUS_BUFFER_TOO_LARGE;
	}

	/*
	 * The caller keeps ownership of the acquired pool block, but must not
	 * access it while the asynchronous reception is pending. The Gatekeeper
	 * fills the block and, once i2c_driver_wait_idle() succeeds, the caller
	 * may inspect the received data and finally release the block.
	 */
	request.operation = I2C_DRIVER_OPERATION_RECEIVE;
	request.device_address = device_address;
	request.memory_address = 0u;
	request.p_data = p_buffer;
	request.length = length;
	request.transfer_timeout = transfer_timeout;
	request.requester = NULL;

	/*
	 * Count the request before queueing it. A higher-priority Gatekeeper may
	 * run immediately after xQueueSendToBack() unblocks it, so incrementing
	 * afterwards could race with the completion-side decrement.
	 */
	taskENTER_CRITICAL();
	g_i2c_driver_async_pending_cnt++;
	taskEXIT_CRITICAL();

	result = xQueueSendToBack(h_queue_i2c_driver,
							  &request,
							  queue_timeout);

	if (pdPASS != result)
	{
		taskENTER_CRITICAL();

		if (0ul < g_i2c_driver_async_pending_cnt)
		{
			g_i2c_driver_async_pending_cnt--;
		}

		taskEXIT_CRITICAL();

		return I2C_DRIVER_STATUS_QUEUE_ERROR;
	}

	return I2C_DRIVER_STATUS_OK;
}

i2c_driver_status_t i2c_driver_wait_idle(TickType_t timeout)
{
	/* Declare & Initialize Function variables */
	TickType_t start_tick;
	UBaseType_t pending_requests;
	uint32_t async_pending;

	if (NULL == h_queue_i2c_driver)
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	start_tick = xTaskGetTickCount();

	for (;;)
	{
		pending_requests = uxQueueMessagesWaiting(h_queue_i2c_driver);

		taskENTER_CRITICAL();
		async_pending = g_i2c_driver_async_pending_cnt;
		taskEXIT_CRITICAL();

		if ((0u == pending_requests) &&
			(0ul == async_pending))
		{
			return I2C_DRIVER_STATUS_OK;
		}

		if (0u == timeout)
		{
			return I2C_DRIVER_STATUS_TIMEOUT;
		}

		if ((portMAX_DELAY != timeout) &&
			((TickType_t)(xTaskGetTickCount() - start_tick) >= timeout))
		{
			return I2C_DRIVER_STATUS_TIMEOUT;
		}

		vTaskDelay(1u);
	}
}

/********************** internal functions definition ************************/
static i2c_driver_status_t i2c_driver_transfer_sync(i2c_driver_operation_t operation,
													uint8_t device_address,
													uint16_t memory_address,
													const uint8_t *p_tx_data,
													uint8_t *p_rx_data,
													uint16_t length,
													uint32_t transfer_timeout,
													TickType_t queue_timeout)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint32_t notification_value;
	uint8_t *p_pool_buffer;
	i2c_driver_status_t driver_status;
	i2c_driver_request_t request;

	if ((NULL == h_queue_i2c_driver) ||
		(NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized) ||
		(0u == length) ||
		(0ul == transfer_timeout) ||
		(device_address > I2C_DRIVER_ADDRESS_MAX) ||
		((I2C_DRIVER_OPERATION_TRANSMIT != operation) &&
		 (I2C_DRIVER_OPERATION_RECEIVE != operation) &&
		 (I2C_DRIVER_OPERATION_MEMORY_READ != operation)))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	if (((I2C_DRIVER_OPERATION_TRANSMIT == operation) && (NULL == p_tx_data)) ||
		((I2C_DRIVER_OPERATION_TRANSMIT != operation) && (NULL == p_rx_data)))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	if (length > I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE)
	{
		return I2C_DRIVER_STATUS_BUFFER_TOO_LARGE;
	}

	p_pool_buffer = NULL;
	driver_status = i2c_driver_memory_pool_acquire(&p_pool_buffer,
													queue_timeout);

	if (I2C_DRIVER_STATUS_OK != driver_status)
	{
		return driver_status;
	}

	if (I2C_DRIVER_OPERATION_TRANSMIT == operation)
	{
		(void)memcpy(p_pool_buffer, p_tx_data, length);
	}

	request.operation = operation;
	request.device_address = device_address;
	request.memory_address = memory_address;
	request.p_data = p_pool_buffer;
	request.length = length;
	request.transfer_timeout = transfer_timeout;
	request.requester = xTaskGetCurrentTaskHandle();

	(void)xTaskNotifyStateClear(NULL);

	result = xQueueSendToBack(h_queue_i2c_driver, &request, queue_timeout);

	if (pdPASS != result)
	{
		(void)i2c_driver_memory_pool_release(p_pool_buffer);
		return I2C_DRIVER_STATUS_QUEUE_ERROR;
	}

	result = xTaskNotifyWait(I2C_DRIVER_NOTIFY_CLEAR_ENTRY,
							 I2C_DRIVER_NOTIFY_CLEAR_EXIT,
							 &notification_value,
							 portMAX_DELAY);

	if (pdTRUE != result)
	{
		if (I2C_DRIVER_OPERATION_TRANSMIT != operation)
		{
			(void)i2c_driver_memory_pool_release(p_pool_buffer);
		}

		return I2C_DRIVER_STATUS_NOTIFICATION_ERROR;
	}

	if (notification_value > (uint32_t)I2C_DRIVER_STATUS_NOTIFICATION_ERROR)
	{
		if (I2C_DRIVER_OPERATION_TRANSMIT != operation)
		{
			(void)i2c_driver_memory_pool_release(p_pool_buffer);
		}

		return I2C_DRIVER_STATUS_NOTIFICATION_ERROR;
	}

	driver_status = (i2c_driver_status_t)notification_value;

	/*
	 * For RX operations, the Gatekeeper leaves the pool block checked out so
	 * the synchronous caller can safely copy the received data before returning
	 * the block to the pool. TX blocks are released directly by the Gatekeeper.
	 */
	if (I2C_DRIVER_OPERATION_TRANSMIT != operation)
	{
		if (I2C_DRIVER_STATUS_OK == driver_status)
		{
			(void)memcpy(p_rx_data, p_pool_buffer, length);
		}

		if (pdPASS != i2c_driver_memory_pool_release(p_pool_buffer))
		{
			return I2C_DRIVER_STATUS_MEMORY_POOL_ERROR;
		}
	}

	return driver_status;
}

static bool i2c_driver_memory_pool_buffer_is_valid(const uint8_t *p_buffer)
{
	uint32_t index;

	if (NULL == p_buffer)
	{
		return false;
	}

	for (index = 0ul; index < I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT; index++)
	{
		if (p_buffer == i2c_driver_memory_pool[index].data)
		{
			return true;
		}
	}

	return false;
}

static void i2c_driver_memory_pool_take_count_update(void)
{
	taskENTER_CRITICAL();
	g_i2c_driver_pool_take_cnt++;
	taskEXIT_CRITICAL();
}

static void i2c_driver_memory_pool_release_count_update(void)
{
	taskENTER_CRITICAL();
	g_i2c_driver_pool_release_cnt++;
	taskEXIT_CRITICAL();
}

static void i2c_driver_memory_pool_error_count_update(void)
{
	taskENTER_CRITICAL();
	g_i2c_driver_pool_error_cnt++;
	taskEXIT_CRITICAL();
}

static void i2c_driver_memory_pool_peak_update(void)
{
	UBaseType_t free_blocks;
	uint32_t used_blocks;

	free_blocks = uxQueueMessagesWaiting(h_queue_i2c_memory_pool);
	used_blocks = (uint32_t)I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT -
				  (uint32_t)free_blocks;

	taskENTER_CRITICAL();

	if (used_blocks > g_i2c_driver_pool_peak_used)
	{
		g_i2c_driver_pool_peak_used = used_blocks;
	}

	taskEXIT_CRITICAL();
}

/********************** end of file ******************************************/
