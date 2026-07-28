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
#include "task_eeprom.h"
#include "task_test.h"

/********************** macros and definitions *******************************/
#define G_TASK_EEPROM_CNT_INI				0ul

#define TASK_EEPROM_DEVICE_ADDRESS_BASE	0x50u
#define TASK_EEPROM_BLOCK_ADDRESS_MASK	0x03u
#define TASK_EEPROM_PAGE_SIZE			16u
#define TASK_EEPROM_TX_BUFFER_SIZE		(TASK_EEPROM_PAGE_SIZE + 1u)

#define TASK_EEPROM_I2C_TIMEOUT			100ul
#define TASK_EEPROM_QUEUE_WAIT			(pdMS_TO_TICKS(100ul))
#define TASK_EEPROM_WRITE_CYCLE_WAIT	(pdMS_TO_TICKS(6ul))

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static i2c_driver_status_t task_eeprom_self_test(const task_eeprom_cmd_t *p_command);

/********************** internal data definition *****************************/
const char *p_task_eeprom_cmd_invalid	= "   ==> EEPROM command: INVALID";
const char *p_task_eeprom_tx_ok			= "   ==> EEPROM I2C polling write: OK";

/********************** external data declaration ****************************/
uint32_t g_task_eeprom_cnt;
uint32_t g_task_eeprom_ok_cnt;
uint32_t g_task_eeprom_error_cnt;

/********************** external functions definition ************************/
/* Task thread */
void task_eeprom(void *parameters)
{
	/* Declare & Initialize Task Function variables */
	BaseType_t result;
	bool notify_test;
	task_eeprom_cmd_t command;
	i2c_driver_status_t status;

	(void)parameters;
	g_task_eeprom_cnt = G_TASK_EEPROM_CNT_INI;
	g_task_eeprom_ok_cnt = G_TASK_EEPROM_CNT_INI;
	g_task_eeprom_error_cnt = G_TASK_EEPROM_CNT_INI;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
	{
		/* Wait indefinitely until an EEPROM command is received. */
		if (pdPASS == xQueueReceive(h_queue_eeprom, &command, portMAX_DELAY))
		{
			/* Update Task Counter */
			g_task_eeprom_cnt++;

			/* Process received EEPROM command. */
			status = I2C_DRIVER_STATUS_OK;
			notify_test = false;

			switch (command.id)
			{
				case TASK_EEPROM_CMD_SELF_TEST:
					LOGGER_INFO("   ==> EEPROM self-test: Address = 0x%04X, Length = %u",
								(unsigned int)command.memory_address,
								(unsigned int)command.length);
					status = task_eeprom_self_test(&command);
					notify_test = true;
					break;

				default:
					status = I2C_DRIVER_STATUS_INVALID_ARGUMENT;
					LOGGER_INFO(p_task_eeprom_cmd_invalid);
					break;
			}

			/* Update EEPROM command result counters. */
			if (I2C_DRIVER_STATUS_OK == status)
			{
				g_task_eeprom_ok_cnt++;
			}
			else
			{
				g_task_eeprom_error_cnt++;
			}

			/* Notify the test task after the page-write sequence is complete. */
			if (true == notify_test)
			{
				result = xTaskNotify(h_task_test,
								 TASK_TEST_NOTIFICATION_EEPROM_DONE,
								 eSetBits);

				configASSERT(pdPASS == result);
			}
		}
	}
}

/********************** internal functions definition ************************/
static i2c_driver_status_t task_eeprom_self_test(const task_eeprom_cmd_t *p_command)
{
	/* Declare & Initialize Function variables */
	uint8_t device_address;
	uint8_t tx_buffer[TASK_EEPROM_TX_BUFFER_SIZE];
	i2c_driver_status_t status;

	/* Validate the page-write request before building the transmit buffer. */
	if ((NULL == p_command) ||
		(0u == p_command->length) ||
		(p_command->length > TASK_EEPROM_PAGE_SIZE) ||
		(((p_command->memory_address & (TASK_EEPROM_PAGE_SIZE - 1u)) +
		  p_command->length) > TASK_EEPROM_PAGE_SIZE))
	{
		LOGGER_INFO("   ==> EEPROM I2C polling write: INVALID ARGUMENT");
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	/*
	 * The upper memory-address bits are part of the AT24C04C/AT24C08C device
	 * address. The first transmitted data byte contains the low word address.
	 */
	device_address = (uint8_t)(TASK_EEPROM_DEVICE_ADDRESS_BASE |
								 ((p_command->memory_address >> 8u) &
								  TASK_EEPROM_BLOCK_ADDRESS_MASK));

	tx_buffer[0] = (uint8_t)p_command->memory_address;
	(void)memcpy(&tx_buffer[1], p_command->data, p_command->length);

	/* Send one EEPROM page-write sequence through the I2C gatekeeper. */
	status = i2c_driver_transmit(device_address,
								 tx_buffer,
								 (uint16_t)(p_command->length + 1u),
								 TASK_EEPROM_I2C_TIMEOUT,
								 TASK_EEPROM_QUEUE_WAIT);

	if (I2C_DRIVER_STATUS_OK == status)
	{
		LOGGER_INFO(p_task_eeprom_tx_ok);

		/* Wait longer than the EEPROM maximum internal write-cycle time. */
		vTaskDelay(TASK_EEPROM_WRITE_CYCLE_WAIT);
	}
	else
	{
		LOGGER_INFO("   ==> EEPROM I2C polling write: ERROR - Status = %u",
					(unsigned int)status);
	}

	return status;
}

/********************** end of file ******************************************/
