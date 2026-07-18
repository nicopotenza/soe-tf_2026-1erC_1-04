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

static i2c_driver_status_t i2c_driver_transfer_sync_chunk(
													i2c_driver_operation_t operation,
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
	 * This is the block-level asynchronous API: one request always receives
	 * into one acquired memory-pool block, so its length remains limited to
	 * I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE.
	 *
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
	uint16_t chunk_length;
	uint16_t offset;
	uint16_t remaining;
	uint16_t current_memory_address;
	i2c_driver_status_t driver_status;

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

	/*
	 * Activity 14 removes the one-block length restriction from synchronous
	 * reception. A logical RX request is split into one or more physical I2C
	 * transfers, each no larger than a memory-pool block. The same pool block
	 * can therefore be acquired, filled, copied, released and reused until the
	 * complete runtime length has been received.
	 *
	 * TX remains a one-block operation because this activity extends the RX
	 * path only. The block-level asynchronous RX API also remains limited to
	 * one pool block per submitted request.
	 */
	if (I2C_DRIVER_OPERATION_TRANSMIT == operation)
	{
		if (length > I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE)
		{
			return I2C_DRIVER_STATUS_BUFFER_TOO_LARGE;
		}

		return i2c_driver_transfer_sync_chunk(operation,
											 device_address,
											 memory_address,
											 p_tx_data,
											 p_rx_data,
											 length,
											 transfer_timeout,
											 queue_timeout);
	}

	/*
	 * A segmented memory read increments the internal memory address for each
	 * chunk. Reject requests whose 16-bit address range would wrap around.
	 */
	if ((I2C_DRIVER_OPERATION_MEMORY_READ == operation) &&
		(((uint32_t)memory_address + (uint32_t)length - 1ul) > UINT16_MAX))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	offset = 0u;
	remaining = length;
	driver_status = I2C_DRIVER_STATUS_OK;

	while ((0u < remaining) &&
		   (I2C_DRIVER_STATUS_OK == driver_status))
	{
		chunk_length =
			(remaining > I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE) ?
			I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE :
			remaining;

		current_memory_address =
			(uint16_t)(memory_address + offset);

		driver_status =
			i2c_driver_transfer_sync_chunk(
				operation,
				device_address,
				current_memory_address,
				NULL,
				&p_rx_data[offset],
				chunk_length,
				transfer_timeout,
				queue_timeout);

		if (I2C_DRIVER_STATUS_OK == driver_status)
		{
			offset =
				(uint16_t)(offset + chunk_length);

			remaining =
				(uint16_t)(remaining - chunk_length);
		}
	}

	return driver_status;
}

static i2c_driver_status_t i2c_driver_transfer_sync_chunk(
													i2c_driver_operation_t operation,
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

	if ((0u == length) ||
		(length > I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE))
	{
		return I2C_DRIVER_STATUS_BUFFER_TOO_LARGE;
	}

	p_pool_buffer = NULL;
	driver_status =
		i2c_driver_memory_pool_acquire(
			&p_pool_buffer,
			queue_timeout);

	if (I2C_DRIVER_STATUS_OK != driver_status)
	{
		return driver_status;
	}

	if (I2C_DRIVER_OPERATION_TRANSMIT == operation)
	{
		(void)memcpy(
			p_pool_buffer,
			p_tx_data,
			length);
	}

	request.operation = operation;
	request.device_address = device_address;
	request.memory_address = memory_address;
	request.p_data = p_pool_buffer;
	request.length = length;
	request.transfer_timeout = transfer_timeout;
	request.requester = xTaskGetCurrentTaskHandle();

	(void)xTaskNotifyStateClear(NULL);

	result =
		xQueueSendToBack(
			h_queue_i2c_driver,
			&request,
			queue_timeout);

	if (pdPASS != result)
	{
		(void)i2c_driver_memory_pool_release(
			p_pool_buffer);

		return I2C_DRIVER_STATUS_QUEUE_ERROR;
	}

	result =
		xTaskNotifyWait(
			I2C_DRIVER_NOTIFY_CLEAR_ENTRY,
			I2C_DRIVER_NOTIFY_CLEAR_EXIT,
			&notification_value,
			portMAX_DELAY);

	if (pdTRUE != result)
	{
		if (I2C_DRIVER_OPERATION_TRANSMIT != operation)
		{
			(void)i2c_driver_memory_pool_release(
				p_pool_buffer);
		}

		return I2C_DRIVER_STATUS_NOTIFICATION_ERROR;
	}

	if (notification_value >
		(uint32_t)I2C_DRIVER_STATUS_NOTIFICATION_ERROR)
	{
		if (I2C_DRIVER_OPERATION_TRANSMIT != operation)
		{
			(void)i2c_driver_memory_pool_release(
				p_pool_buffer);
		}

		return I2C_DRIVER_STATUS_NOTIFICATION_ERROR;
	}

	driver_status =
		(i2c_driver_status_t)notification_value;

	/*
	 * For RX operations, the Gatekeeper leaves the pool block checked out so
	 * the synchronous caller can copy the received chunk before the block is
	 * returned to the pool and potentially reused by the next chunk.
	 *
	 * TX blocks are released directly by the Gatekeeper.
	 */
	if (I2C_DRIVER_OPERATION_TRANSMIT != operation)
	{
		if (I2C_DRIVER_STATUS_OK == driver_status)
		{
			(void)memcpy(
				p_rx_data,
				p_pool_buffer,
				length);
		}

		if (pdPASS !=
			i2c_driver_memory_pool_release(
				p_pool_buffer))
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
