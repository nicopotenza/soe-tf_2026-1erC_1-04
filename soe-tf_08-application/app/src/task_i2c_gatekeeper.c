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
#define G_TASK_I2C_GATEKEEPER_CNT_INI	0ul
#define I2C_DRIVER_ADDRESS_SHIFT		1u

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static i2c_driver_status_t task_i2c_gatekeeper_map_status(HAL_StatusTypeDef hal_status);

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/
extern I2C_HandleTypeDef hi2c1;

uint32_t g_task_i2c_gatekeeper_cnt;
uint32_t g_task_i2c_gatekeeper_ok_cnt;
uint32_t g_task_i2c_gatekeeper_error_cnt;
uint32_t g_task_i2c_gatekeeper_tx_cnt;
uint32_t g_task_i2c_gatekeeper_rx_cnt;

/********************** external functions definition ************************/
/* Task thread */
void task_i2c_gatekeeper(void *parameters)
{
	/* Declare & Initialize Task Function variables */
	BaseType_t result;
	HAL_StatusTypeDef hal_status;
	i2c_driver_status_t driver_status;
	i2c_driver_request_t request;

	(void)parameters;
	g_task_i2c_gatekeeper_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_ok_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_error_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_tx_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;
	g_task_i2c_gatekeeper_rx_cnt = G_TASK_I2C_GATEKEEPER_CNT_INI;

	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	for (;;)
	{
		if (pdPASS == xQueueReceive(h_queue_i2c_driver, &request, portMAX_DELAY))
		{
			g_task_i2c_gatekeeper_cnt++;

			if ((NULL == request.p_data) ||
				(0u == request.length) ||
				(0ul == request.transfer_timeout))
			{
				driver_status = I2C_DRIVER_STATUS_INVALID_ARGUMENT;
			}
			else if (I2C_DRIVER_OPERATION_TRANSMIT == request.operation)
			{
				g_task_i2c_gatekeeper_tx_cnt++;

				hal_status = HAL_I2C_Master_Transmit(&hi2c1,
												((uint16_t)request.device_address << I2C_DRIVER_ADDRESS_SHIFT),
												request.p_data,
												request.length,
												request.transfer_timeout);

				driver_status = task_i2c_gatekeeper_map_status(hal_status);
			}
			else if (I2C_DRIVER_OPERATION_RECEIVE == request.operation)
			{
				g_task_i2c_gatekeeper_rx_cnt++;

				hal_status = HAL_I2C_Master_Receive(&hi2c1,
											   ((uint16_t)request.device_address << I2C_DRIVER_ADDRESS_SHIFT),
											   request.p_data,
											   request.length,
											   request.transfer_timeout);

				driver_status = task_i2c_gatekeeper_map_status(hal_status);
			}
			else if (I2C_DRIVER_OPERATION_MEMORY_READ == request.operation)
			{
				g_task_i2c_gatekeeper_rx_cnt++;

				/*
				 * Perform the random-read address phase using a 16-bit internal
				 * memory address, followed by the known-length polling reception.
				 * HAL_I2C_Mem_Read() performs the complete combined transaction.
				 */
				hal_status = HAL_I2C_Mem_Read(&hi2c1,
										 ((uint16_t)request.device_address << I2C_DRIVER_ADDRESS_SHIFT),
										 request.memory_address,
										 I2C_MEMADD_SIZE_16BIT,
										 request.p_data,
										 request.length,
										 request.transfer_timeout);

				driver_status = task_i2c_gatekeeper_map_status(hal_status);
			}
			else
			{
				driver_status = I2C_DRIVER_STATUS_INVALID_ARGUMENT;
			}

			/*
			 * TX blocks contain driver-owned copies and can be returned as soon
			 * as the physical transfer ends. RX blocks must remain available
			 * to the receiver: synchronous RX is released by the driver after
			 * copying to the caller, while asynchronous RX is released by the
			 * caller after i2c_driver_wait_idle() confirms completion.
			 */
			if (I2C_DRIVER_OPERATION_TRANSMIT == request.operation)
			{
				if (pdPASS != i2c_driver_memory_pool_release(request.p_data))
				{
					driver_status = I2C_DRIVER_STATUS_MEMORY_POOL_ERROR;
				}
			}

			/* Mark asynchronous reception completion after the buffer is stable. */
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

			if (NULL != request.requester)
			{
				result = xTaskNotify(request.requester,
									 (uint32_t)driver_status,
									 eSetValueWithOverwrite);

				configASSERT(pdPASS == result);
			}
		}
	}
}

/********************** internal functions definition ************************/
static i2c_driver_status_t task_i2c_gatekeeper_map_status(HAL_StatusTypeDef hal_status)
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

/********************** end of file ******************************************/
