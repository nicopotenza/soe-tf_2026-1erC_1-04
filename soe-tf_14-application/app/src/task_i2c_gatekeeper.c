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

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "i2c_driver.h"
#include "task_i2c_gatekeeper.h"

/********************** macros and definitions *******************************/
#define G_TASK_I2C_GATEKEEPER_CNT_INI			0ul
#define I2C_DRIVER_ADDRESS_SHIFT				1u

#define TASK_I2C_GATEKEEPER_NOTIFY_TX_COMPLETE		(1ul << 0)
#define TASK_I2C_GATEKEEPER_NOTIFY_RX_COMPLETE		(1ul << 1)
#define TASK_I2C_GATEKEEPER_NOTIFY_MEM_RX_COMPLETE	(1ul << 2)
#define TASK_I2C_GATEKEEPER_NOTIFY_ERROR			(1ul << 3)

#define TASK_I2C_GATEKEEPER_NOTIFY_CLEAR_ENTRY	UINT32_MAX
#define TASK_I2C_GATEKEEPER_NOTIFY_CLEAR_EXIT	UINT32_MAX

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static i2c_driver_status_t task_i2c_gatekeeper_map_status(HAL_StatusTypeDef hal_status);

static i2c_driver_status_t task_i2c_gatekeeper_wait_transfer(
	uint32_t transfer_timeout,
	uint32_t completion_bit);

static void task_i2c_gatekeeper_notify_from_isr(uint32_t notification_bit);

/********************** internal data definition *****************************/
static volatile uint8_t task_i2c_gatekeeper_transfer_active;

/********************** external data declaration ****************************/
extern I2C_HandleTypeDef hi2c1;

uint32_t g_task_i2c_gatekeeper_cnt;
uint32_t g_task_i2c_gatekeeper_ok_cnt;
uint32_t g_task_i2c_gatekeeper_error_cnt;

uint32_t g_task_i2c_gatekeeper_tx_cnt;
uint32_t g_task_i2c_gatekeeper_rx_cnt;
uint32_t g_task_i2c_gatekeeper_timeout_cnt;

uint32_t g_task_i2c_gatekeeper_dma_start_cnt;

volatile uint32_t g_task_i2c_gatekeeper_tx_dma_cplt_cnt;
volatile uint32_t g_task_i2c_gatekeeper_rx_dma_cplt_cnt;
volatile uint32_t g_task_i2c_gatekeeper_mem_rx_dma_cplt_cnt;
volatile uint32_t g_task_i2c_gatekeeper_error_isr_cnt;

/********************** external functions definition ************************/
/* Task thread */
void task_i2c_gatekeeper(void *parameters)
{
	/* Declare & Initialize Task Function variables */
	BaseType_t result;
	HAL_StatusTypeDef hal_status;
	i2c_driver_status_t driver_status;
	i2c_driver_request_t request;
	uint32_t completion_bit;

	(void)parameters;

	g_task_i2c_gatekeeper_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_ok_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_error_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;

	g_task_i2c_gatekeeper_tx_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_rx_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_timeout_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;

	g_task_i2c_gatekeeper_dma_start_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;

	g_task_i2c_gatekeeper_tx_dma_cplt_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_rx_dma_cplt_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_mem_rx_dma_cplt_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_error_isr_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;

	task_i2c_gatekeeper_transfer_active = 0u;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu",
				pcTaskGetName(NULL),
				xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
	{
		/* Wait indefinitely until an I2C transfer request is received. */
		if (pdPASS == xQueueReceive(h_queue_i2c_driver,
								   &request,
								   portMAX_DELAY))
		{
			g_task_i2c_gatekeeper_cnt++;

			driver_status = I2C_DRIVER_STATUS_OK;
			completion_bit = 0ul;

			if ((NULL == request.p_data) ||
				(0u == request.length) ||
				(0ul == request.transfer_timeout))
			{
				driver_status = I2C_DRIVER_STATUS_INVALID_ARGUMENT;
			}
			else
			{
				/*
				 * Clear stale notification state before starting the non-blocking
				 * DMA transfer. The Gatekeeper is the only task permitted
				 * to access I2C1 directly.
				 */
				(void)xTaskNotifyStateClear(NULL);
				task_i2c_gatekeeper_transfer_active = 1u;

				switch (request.operation)
				{
					case I2C_DRIVER_OPERATION_TRANSMIT:
						g_task_i2c_gatekeeper_tx_cnt++;
						completion_bit =
							TASK_I2C_GATEKEEPER_NOTIFY_TX_COMPLETE;

						hal_status =
							HAL_I2C_Master_Transmit_DMA(
								&hi2c1,
								((uint16_t)request.device_address <<
								 I2C_DRIVER_ADDRESS_SHIFT),
								request.p_data,
								request.length);
						break;

					case I2C_DRIVER_OPERATION_RECEIVE:
						g_task_i2c_gatekeeper_rx_cnt++;
						completion_bit =
							TASK_I2C_GATEKEEPER_NOTIFY_RX_COMPLETE;

						/*
						 * Treat every generic master reception request as one
						 * complete and independent I2C frame. This is the
						 * validated Activity 12 DMA RX scheme and prevents
						 * transfer state from carrying between requests of
						 * different lengths.
						 */
						hal_status =
							HAL_I2C_Master_Seq_Receive_DMA(
								&hi2c1,
								((uint16_t)request.device_address <<
								 I2C_DRIVER_ADDRESS_SHIFT),
								request.p_data,
								request.length,
								I2C_FIRST_AND_LAST_FRAME);
						break;

					case I2C_DRIVER_OPERATION_MEMORY_READ:
						g_task_i2c_gatekeeper_rx_cnt++;
						completion_bit =
							TASK_I2C_GATEKEEPER_NOTIFY_MEM_RX_COMPLETE;

						hal_status =
							HAL_I2C_Mem_Read_DMA(
								&hi2c1,
								((uint16_t)request.device_address <<
								 I2C_DRIVER_ADDRESS_SHIFT),
								request.memory_address,
								I2C_MEMADD_SIZE_16BIT,
								request.p_data,
								request.length);
						break;

					default:
						task_i2c_gatekeeper_transfer_active = 0u;
						hal_status = HAL_ERROR;
						driver_status =
							I2C_DRIVER_STATUS_INVALID_ARGUMENT;
						break;
				}

				if (I2C_DRIVER_STATUS_OK == driver_status)
				{
					if (HAL_OK == hal_status)
					{
						g_task_i2c_gatekeeper_dma_start_cnt++;

						/*
						 * The Gatekeeper blocks while DMA transfers the payload.
						 * Other ready tasks and the Idle task may execute until
						 * the completion callback wakes the Gatekeeper.
						 */
						driver_status =
							task_i2c_gatekeeper_wait_transfer(
								request.transfer_timeout,
								completion_bit);
					}
					else
					{
						task_i2c_gatekeeper_transfer_active = 0u;
						driver_status =
							task_i2c_gatekeeper_map_status(
								hal_status);
					}
				}
			}

			/*
			 * TX requests use driver-owned pool copies, so the Gatekeeper returns
			 * their blocks once the physical DMA-backed transfer finishes.
			 *
			 * RX blocks must remain available to the receiver:
			 * - synchronous RX is released by the driver after copying the data;
			 * - asynchronous RX remains checked out until the caller validates
			 *   the received data and explicitly returns the block to the pool.
			 */
			if (I2C_DRIVER_OPERATION_TRANSMIT == request.operation)
			{
				if (pdPASS != i2c_driver_memory_pool_release(request.p_data))
				{
					driver_status = I2C_DRIVER_STATUS_MEMORY_POOL_ERROR;
				}
			}

			/*
			 * A NULL requester identifies an asynchronous pool-backed RX request.
			 * Mark it complete only after the DMA transfer has ended and the
			 * destination block is stable for the caller.
			 */
			if (NULL == request.requester)
			{
				taskENTER_CRITICAL();

				if (0ul < g_i2c_driver_async_pending_cnt)
				{
					g_i2c_driver_async_pending_cnt--;
				}

				taskEXIT_CRITICAL();
			}

			if (I2C_DRIVER_STATUS_OK == driver_status)
			{
				g_task_i2c_gatekeeper_ok_cnt++;
			}
			else
			{
				g_task_i2c_gatekeeper_error_cnt++;
			}

			/*
			 * Activity 14 keeps the synchronous public API for normal transfers.
			 * Pool-backed asynchronous RX requests use requester == NULL and are
			 * synchronized later through i2c_driver_wait_idle().
			 */
			if (NULL != request.requester)
			{
				result =
					xTaskNotify(
						request.requester,
						(uint32_t)driver_status,
						eSetValueWithOverwrite);

				configASSERT(pdPASS == result);
			}
		}
	}
}

/* I2C master-transmission-complete callback after DMA transfer completion. */
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
	if ((NULL != hi2c) &&
		(I2C1 == hi2c->Instance) &&
		(0u != task_i2c_gatekeeper_transfer_active))
	{
		task_i2c_gatekeeper_transfer_active = 0u;
		g_task_i2c_gatekeeper_tx_dma_cplt_cnt++;

		task_i2c_gatekeeper_notify_from_isr(
			TASK_I2C_GATEKEEPER_NOTIFY_TX_COMPLETE);
	}
}

/* I2C master-reception-complete callback after DMA transfer completion. */
void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
	if ((NULL != hi2c) &&
		(I2C1 == hi2c->Instance) &&
		(0u != task_i2c_gatekeeper_transfer_active))
	{
		task_i2c_gatekeeper_transfer_active = 0u;
		g_task_i2c_gatekeeper_rx_dma_cplt_cnt++;

		task_i2c_gatekeeper_notify_from_isr(
			TASK_I2C_GATEKEEPER_NOTIFY_RX_COMPLETE);
	}
}

/* I2C memory-reception-complete callback after DMA transfer completion. */
void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
	if ((NULL != hi2c) &&
		(I2C1 == hi2c->Instance) &&
		(0u != task_i2c_gatekeeper_transfer_active))
	{
		task_i2c_gatekeeper_transfer_active = 0u;
		g_task_i2c_gatekeeper_mem_rx_dma_cplt_cnt++;

		task_i2c_gatekeeper_notify_from_isr(
			TASK_I2C_GATEKEEPER_NOTIFY_MEM_RX_COMPLETE);
	}
}

/* I2C error callback. DMA errors are reported through the I2C HAL error path. */
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
	if ((NULL != hi2c) &&
		(I2C1 == hi2c->Instance) &&
		(0u != task_i2c_gatekeeper_transfer_active))
	{
		task_i2c_gatekeeper_transfer_active = 0u;
		g_task_i2c_gatekeeper_error_isr_cnt++;

		task_i2c_gatekeeper_notify_from_isr(
			TASK_I2C_GATEKEEPER_NOTIFY_ERROR);
	}
}

/********************** internal functions definition ************************/
static i2c_driver_status_t task_i2c_gatekeeper_map_status(
	HAL_StatusTypeDef hal_status)
{
	switch (hal_status)
	{
		case HAL_OK:
			return I2C_DRIVER_STATUS_OK;

		case HAL_BUSY:
			return I2C_DRIVER_STATUS_BUSY;

		case HAL_TIMEOUT:
			return I2C_DRIVER_STATUS_TIMEOUT;

		case HAL_ERROR:
		default:
			return I2C_DRIVER_STATUS_ERROR;
	}
}

static i2c_driver_status_t task_i2c_gatekeeper_wait_transfer(
	uint32_t transfer_timeout,
	uint32_t completion_bit)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint32_t notification_value;
	TickType_t wait_ticks;

	wait_ticks = pdMS_TO_TICKS(transfer_timeout);

	if (0u == wait_ticks)
	{
		wait_ticks = 1u;
	}

	result =
		xTaskNotifyWait(
			TASK_I2C_GATEKEEPER_NOTIFY_CLEAR_ENTRY,
			TASK_I2C_GATEKEEPER_NOTIFY_CLEAR_EXIT,
			&notification_value,
			wait_ticks);

	if (pdTRUE != result)
	{
		/*
		 * Ignore a possible late callback and request an asynchronous abort of
		 * the active master transfer. HAL_I2C_Master_Abort_IT() is used by the
		 * HAL for aborting an active master IT or DMA communication.
		 */
		task_i2c_gatekeeper_transfer_active = 0u;
		g_task_i2c_gatekeeper_timeout_cnt++;

		(void)HAL_I2C_Master_Abort_IT(
			&hi2c1,
			hi2c1.Devaddress);

		return I2C_DRIVER_STATUS_TIMEOUT;
	}

	if (0ul !=
		(notification_value &
		 TASK_I2C_GATEKEEPER_NOTIFY_ERROR))
	{
		return I2C_DRIVER_STATUS_ERROR;
	}

	if (0ul !=
		(notification_value &
		 completion_bit))
	{
		return I2C_DRIVER_STATUS_OK;
	}

	return I2C_DRIVER_STATUS_NOTIFICATION_ERROR;
}

static void task_i2c_gatekeeper_notify_from_isr(
	uint32_t notification_bit)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	BaseType_t higher_priority_task_woken;

	higher_priority_task_woken = pdFALSE;

	if (NULL != h_task_i2c_gatekeeper)
	{
		result =
			xTaskNotifyFromISR(
				h_task_i2c_gatekeeper,
				notification_bit,
				eSetBits,
				&higher_priority_task_woken);

		configASSERT(pdPASS == result);

		portYIELD_FROM_ISR(
			higher_priority_task_woken);
	}
}

/********************** end of file ******************************************/
