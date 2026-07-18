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

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
	{
		/* Wait indefinitely until an I2C transmission request is received. */
		if (pdPASS == xQueueReceive(h_queue_i2c_driver, &request, portMAX_DELAY))
		{
			/* Update Task Counter */
			g_task_i2c_gatekeeper_cnt++;

			/* Validate the request before accessing the peripheral. */
			if ((NULL == request.p_data) ||
				(0u == request.length))
			{
				driver_status = I2C_DRIVER_STATUS_INVALID_ARGUMENT;
			}
			else
			{
				/*
				 * Perform the Activity 02 blocking transmission in polling mode.
				 * This is the only task permitted to access I2C1 directly.
				 */
				hal_status = HAL_I2C_Master_Transmit(&hi2c1,
												((uint16_t)request.device_address << I2C_DRIVER_ADDRESS_SHIFT),
												request.p_data,
												request.length,
												request.transfer_timeout);

				driver_status = task_i2c_gatekeeper_map_status(hal_status);
			}

			/* Return the transmission block to the memory pool before notifying. */
			if (NULL != request.p_data)
			{
				if (pdPASS != i2c_driver_memory_pool_release(request.p_data))
				{
					driver_status = I2C_DRIVER_STATUS_MEMORY_POOL_ERROR;
				}
			}

			/* Update transmission result counters. */
			if (I2C_DRIVER_STATUS_OK == driver_status)
			{
				g_task_i2c_gatekeeper_ok_cnt++;
			}
			else
			{
				g_task_i2c_gatekeeper_error_cnt++;
			}

			/*
			 * Notify synchronous requesters only.
			 * Asynchronous requests use a NULL requester and complete when
			 * the gatekeeper returns their buffer to the memory pool.
			 */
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
	/* Map the STM32 HAL result into the driver public status type. */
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
