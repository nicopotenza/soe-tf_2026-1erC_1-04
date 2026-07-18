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

/********************** internal data definition *****************************/
static i2c_driver_memory_block_t i2c_driver_memory_pool[I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT];
static bool i2c_driver_memory_pool_initialized;

/********************** external data declaration ****************************/
uint32_t g_i2c_driver_pool_take_cnt;
uint32_t g_i2c_driver_pool_release_cnt;
uint32_t g_i2c_driver_pool_error_cnt;
uint32_t g_i2c_driver_pool_peak_used;

/********************** external functions definition ************************/
BaseType_t i2c_driver_memory_pool_init(void)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint32_t index;
	uint8_t *p_buffer;

	/* Validate the queue created to hold available memory-pool pointers. */
	if (NULL == h_queue_i2c_memory_pool)
	{
		return pdFAIL;
	}

	/* Reset the pool queue and all diagnostic counters. */
	result = xQueueReset(h_queue_i2c_memory_pool);

	if (pdPASS != result)
	{
		return pdFAIL;
	}

	g_i2c_driver_pool_take_cnt = 0ul;
	g_i2c_driver_pool_release_cnt = 0ul;
	g_i2c_driver_pool_error_cnt = 0ul;
	g_i2c_driver_pool_peak_used = 0ul;
	i2c_driver_memory_pool_initialized = false;

	/* Insert one pointer for each static block into the free-buffer queue. */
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

	/* Validate output pointer and memory-pool availability. */
	if ((NULL == pp_buffer) ||
		(NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	*pp_buffer = NULL;
	p_buffer = NULL;

	/* Obtain exclusive ownership of one pre-allocated transmission buffer. */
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

i2c_driver_status_t i2c_driver_transmit(uint8_t device_address,
										const uint8_t *p_data,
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

	/* Validate transmission parameters and memory-pool availability. */
	if ((NULL == h_queue_i2c_driver) ||
		(NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized) ||
		(NULL == p_data) ||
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

	/* Obtain exclusive ownership of one pre-allocated transmission buffer. */
	p_pool_buffer = NULL;
	driver_status = i2c_driver_memory_pool_acquire(&p_pool_buffer,
													queue_timeout);

	if (I2C_DRIVER_STATUS_OK != driver_status)
	{
		return driver_status;
	}

	/* Copy caller-owned data into the block now owned by the driver. */
	(void)memcpy(p_pool_buffer, p_data, length);

	/* Prepare the request copied into the gatekeeper queue. */
	request.device_address = device_address;
	request.p_data = p_pool_buffer;
	request.length = length;
	request.transfer_timeout = transfer_timeout;
	request.requester = xTaskGetCurrentTaskHandle();

	/* Reserve the calling task notification for the driver response. */
	(void)xTaskNotifyStateClear(NULL);

	/* Transfer buffer ownership to the I2C gatekeeper task. */
	result = xQueueSendToBack(h_queue_i2c_driver, &request, queue_timeout);

	if (pdPASS != result)
	{
		if (pdPASS != i2c_driver_memory_pool_release(p_pool_buffer))
		{
			return I2C_DRIVER_STATUS_MEMORY_POOL_ERROR;
		}

		return I2C_DRIVER_STATUS_QUEUE_ERROR;
	}

	/* Wait until the gatekeeper completes the interrupt transfer. */
	result = xTaskNotifyWait(I2C_DRIVER_NOTIFY_CLEAR_ENTRY,
							 I2C_DRIVER_NOTIFY_CLEAR_EXIT,
							 &notification_value,
							 portMAX_DELAY);

	if (pdTRUE != result)
	{
		return I2C_DRIVER_STATUS_NOTIFICATION_ERROR;
	}

	if (notification_value > (uint32_t)I2C_DRIVER_STATUS_NOTIFICATION_ERROR)
	{
		return I2C_DRIVER_STATUS_NOTIFICATION_ERROR;
	}

	return (i2c_driver_status_t)notification_value;
}

i2c_driver_status_t i2c_driver_transmit_async(uint8_t device_address,
											  uint8_t *p_buffer,
											  uint16_t length,
											  uint32_t transfer_timeout,
											  TickType_t queue_timeout)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	i2c_driver_request_t request;

	/*
	 * The caller must own a block previously obtained with
	 * i2c_driver_memory_pool_acquire().
	 */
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
	 * A NULL requester marks an asynchronous request.
	 * Once the queue operation succeeds, buffer ownership belongs to
	 * the gatekeeper until it returns the block to the memory pool.
	 */
	request.device_address = device_address;
	request.p_data = p_buffer;
	request.length = length;
	request.transfer_timeout = transfer_timeout;
	request.requester = NULL;

	result = xQueueSendToBack(h_queue_i2c_driver,
							  &request,
							  queue_timeout);

	if (pdPASS != result)
	{
		/*
		 * Ownership remains with the caller when the request cannot
		 * be queued. The caller is responsible for releasing the block.
		 */
		return I2C_DRIVER_STATUS_QUEUE_ERROR;
	}

	return I2C_DRIVER_STATUS_OK;
}

i2c_driver_status_t i2c_driver_wait_idle(TickType_t timeout)
{
	/* Declare & Initialize Function variables */
	TickType_t start_tick;
	UBaseType_t pending_requests;
	UBaseType_t free_buffers;

	if ((NULL == h_queue_i2c_driver) ||
		(NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	start_tick = xTaskGetTickCount();

	for (;;)
	{
		pending_requests = uxQueueMessagesWaiting(h_queue_i2c_driver);
		free_buffers = uxQueueMessagesWaiting(h_queue_i2c_memory_pool);

		/*
		 * A full memory pool guarantees that no submitted transfer still
		 * owns a block. Together with an empty request queue, the driver
		 * has no pending or active work.
		 */
		if ((0u == pending_requests) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT == free_buffers))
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

BaseType_t i2c_driver_memory_pool_release(uint8_t *p_buffer)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;

	/* Only valid blocks from the static pool can be returned. */
	if ((NULL == h_queue_i2c_memory_pool) ||
		(false == i2c_driver_memory_pool_initialized) ||
		(false == i2c_driver_memory_pool_buffer_is_valid(p_buffer)))
	{
		i2c_driver_memory_pool_error_count_update();
		return pdFAIL;
	}

	/* Return ownership of the block to the free-buffer queue. */
	result = xQueueSendToBack(h_queue_i2c_memory_pool, &p_buffer, 0u);

	if (pdPASS != result)
	{
		i2c_driver_memory_pool_error_count_update();
		return pdFAIL;
	}

	i2c_driver_memory_pool_release_count_update();
	return pdPASS;
}

/********************** internal functions definition ************************/
static bool i2c_driver_memory_pool_buffer_is_valid(const uint8_t *p_buffer)
{
	/* Declare & Initialize Function variables */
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
	/* Protect diagnostic read-modify-write access from task preemption. */
	taskENTER_CRITICAL();
	g_i2c_driver_pool_take_cnt++;
	taskEXIT_CRITICAL();
}

static void i2c_driver_memory_pool_release_count_update(void)
{
	/* Protect diagnostic read-modify-write access from task preemption. */
	taskENTER_CRITICAL();
	g_i2c_driver_pool_release_cnt++;
	taskEXIT_CRITICAL();
}

static void i2c_driver_memory_pool_error_count_update(void)
{
	/* Protect diagnostic read-modify-write access from task preemption. */
	taskENTER_CRITICAL();
	g_i2c_driver_pool_error_cnt++;
	taskEXIT_CRITICAL();
}

static void i2c_driver_memory_pool_peak_update(void)
{
	/* Declare & Initialize Function variables */
	UBaseType_t free_blocks;
	uint32_t used_blocks;

	free_blocks = uxQueueMessagesWaiting(h_queue_i2c_memory_pool);
	used_blocks = (uint32_t)I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT -
				  (uint32_t)free_blocks;

	/* Record the maximum simultaneous number of checked-out blocks. */
	taskENTER_CRITICAL();

	if (used_blocks > g_i2c_driver_pool_peak_used)
	{
		g_i2c_driver_pool_peak_used = used_blocks;
	}

	taskEXIT_CRITICAL();
}

/********************** end of file ******************************************/
