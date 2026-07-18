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

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "i2c_driver.h"
#include "task_display.h"
#include "task_test.h"

/********************** macros and definitions *******************************/
#define G_TASK_DISPLAY_CNT_INI				0ul

#define TASK_DISPLAY_PCF8574_ADDRESS		0x27u

/* Common PCF8574 backpack assignment: P0=RS, P1=RW, P2=E, P3=BL. */
#define TASK_DISPLAY_PCF8574_RS			0x01u
#define TASK_DISPLAY_PCF8574_RW			0x02u
#define TASK_DISPLAY_PCF8574_EN			0x04u
#define TASK_DISPLAY_PCF8574_BL			0x08u
#define TASK_DISPLAY_PCF8574_DATA_MASK	0xF0u

#define TASK_DISPLAY_LCD_FUNCTION_SET	0x28u
#define TASK_DISPLAY_LCD_DISPLAY_OFF	0x08u
#define TASK_DISPLAY_LCD_DISPLAY_ON		0x0Cu
#define TASK_DISPLAY_LCD_CLEAR			0x01u
#define TASK_DISPLAY_LCD_ENTRY_MODE		0x06u
#define TASK_DISPLAY_LCD_SET_DDRAM		0x80u
#define TASK_DISPLAY_LCD_LINE_1_ADDR	0x00u
#define TASK_DISPLAY_LCD_LINE_2_ADDR	0x40u
#define TASK_DISPLAY_LCD_LINE_3_ADDR	0x14u
#define TASK_DISPLAY_LCD_LINE_4_ADDR	0x54u

#define TASK_DISPLAY_I2C_TIMEOUT			100ul
#define TASK_DISPLAY_QUEUE_WAIT			(pdMS_TO_TICKS(100ul))

#define TASK_DISPLAY_POWER_ON_WAIT		(pdMS_TO_TICKS(50ul))
#define TASK_DISPLAY_INIT_LONG_WAIT		(pdMS_TO_TICKS(5ul))
#define TASK_DISPLAY_INIT_SHORT_WAIT	(pdMS_TO_TICKS(1ul))
#define TASK_DISPLAY_INSTRUCTION_WAIT	(pdMS_TO_TICKS(1ul))
#define TASK_DISPLAY_CLEAR_WAIT			(pdMS_TO_TICKS(2ul))

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static i2c_driver_status_t task_display_lcd_init(void);
static i2c_driver_status_t task_display_lcd_clear(void);
static i2c_driver_status_t task_display_lcd_write_line(uint8_t line,
													const char *p_text);
static i2c_driver_status_t task_display_lcd_write_byte(uint8_t value,
													 bool is_data);
static i2c_driver_status_t task_display_lcd_write_nibble(uint8_t nibble,
													   uint8_t control);
static i2c_driver_status_t task_display_pcf8574_write(uint8_t value);

/********************** internal data definition *****************************/
const char *p_task_display_cmd_init		= "   ==> Display command: INIT";
const char *p_task_display_cmd_clear		= "   ==> Display command: CLEAR";
const char *p_task_display_cmd_invalid	= "   ==> Display command: INVALID";
const char *p_task_display_lcd_init_ok	= "   ==> Display LCD initialization: OK";

static bool task_display_lcd_initialized;

/********************** external data declaration ****************************/
uint32_t g_task_display_cnt;
uint32_t g_task_display_ok_cnt;
uint32_t g_task_display_error_cnt;

/********************** external functions definition ************************/
/* Task thread */
void task_display(void *parameters)
{
	/* Declare & Initialize Task Function variables */
	BaseType_t result;
	bool notify_test;
	task_display_cmd_t command;
	i2c_driver_status_t status;

	(void)parameters;
	g_task_display_cnt = G_TASK_DISPLAY_CNT_INI;
	g_task_display_ok_cnt = G_TASK_DISPLAY_CNT_INI;
	g_task_display_error_cnt = G_TASK_DISPLAY_CNT_INI;
	task_display_lcd_initialized = false;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
	{
		/* Wait indefinitely until a display command is received. */
		if (pdPASS == xQueueReceive(h_queue_display, &command, portMAX_DELAY))
		{
			/* Update Task Counter */
			g_task_display_cnt++;

			/* Process received display command. */
			status = I2C_DRIVER_STATUS_OK;
			notify_test = false;

			switch (command.id)
			{
				case TASK_DISPLAY_CMD_INIT:
					LOGGER_INFO(p_task_display_cmd_init);
					status = task_display_lcd_init();

					if (I2C_DRIVER_STATUS_OK == status)
					{
						task_display_lcd_initialized = true;
						LOGGER_INFO(p_task_display_lcd_init_ok);
					}
					else
					{
						task_display_lcd_initialized = false;
						LOGGER_INFO("   ==> Display LCD initialization: ERROR - Status = %u",
								(unsigned int)status);
					}
					break;

				case TASK_DISPLAY_CMD_CLEAR:
					LOGGER_INFO(p_task_display_cmd_clear);

					if (true == task_display_lcd_initialized)
					{
						status = task_display_lcd_clear();
					}
					else
					{
						status = I2C_DRIVER_STATUS_ERROR;
					}

					if (I2C_DRIVER_STATUS_OK != status)
					{
						LOGGER_INFO("   ==> Display clear: ERROR - Status = %u",
								(unsigned int)status);
					}
					break;

				case TASK_DISPLAY_CMD_WRITE_LINE_1:
					LOGGER_INFO("   ==> Display line 1: %s", command.text);

					if (true == task_display_lcd_initialized)
					{
						status = task_display_lcd_write_line(1u, command.text);
					}
					else
					{
						status = I2C_DRIVER_STATUS_ERROR;
					}

					if (I2C_DRIVER_STATUS_OK != status)
					{
						LOGGER_INFO("   ==> Display line 1: ERROR - Status = %u",
								(unsigned int)status);
					}
					break;

				case TASK_DISPLAY_CMD_WRITE_LINE_2:
					LOGGER_INFO("   ==> Display line 2: %s", command.text);

					if (true == task_display_lcd_initialized)
					{
						status = task_display_lcd_write_line(2u, command.text);
					}
					else
					{
						status = I2C_DRIVER_STATUS_ERROR;
					}

					if (I2C_DRIVER_STATUS_OK != status)
					{
						LOGGER_INFO("   ==> Display line 2: ERROR - Status = %u",
								(unsigned int)status);
					}
					break;

				case TASK_DISPLAY_CMD_WRITE_LINE_3:
					LOGGER_INFO("   ==> Display line 3: %s", command.text);

					if (true == task_display_lcd_initialized)
					{
						status = task_display_lcd_write_line(3u, command.text);
					}
					else
					{
						status = I2C_DRIVER_STATUS_ERROR;
					}

					if (I2C_DRIVER_STATUS_OK != status)
					{
						LOGGER_INFO("   ==> Display line 3: ERROR - Status = %u",
								(unsigned int)status);
					}
					break;

				case TASK_DISPLAY_CMD_WRITE_LINE_4:
					LOGGER_INFO("   ==> Display line 4: %s", command.text);

					if (true == task_display_lcd_initialized)
					{
						status = task_display_lcd_write_line(4u, command.text);
					}
					else
					{
						status = I2C_DRIVER_STATUS_ERROR;
					}

					if (I2C_DRIVER_STATUS_OK != status)
					{
						LOGGER_INFO("   ==> Display line 4: ERROR - Status = %u",
								(unsigned int)status);
					}

					notify_test = true;
					break;

				default:
					status = I2C_DRIVER_STATUS_INVALID_ARGUMENT;
					LOGGER_INFO(p_task_display_cmd_invalid);
					break;
			}

			/* Update display command result counters. */
			if (I2C_DRIVER_STATUS_OK == status)
			{
				g_task_display_ok_cnt++;
			}
			else
			{
				g_task_display_error_cnt++;
			}

			/* Notify the test task when the complete 20 x 4 message was processed. */
			if (true == notify_test)
			{
				result = xTaskNotify(h_task_test,
								 TASK_TEST_NOTIFICATION_DISPLAY_DONE,
								 eSetBits);

				configASSERT(pdPASS == result);
			}
		}
	}
}

/********************** internal functions definition ************************/
static i2c_driver_status_t task_display_lcd_init(void)
{
	/* Declare & Initialize Function variables */
	i2c_driver_status_t status;

	/* Wait until the LCD supply is stable before starting the 4-bit sequence. */
	vTaskDelay(TASK_DISPLAY_POWER_ON_WAIT);

	/* Force the controller into a known 8-bit state using three 0x3 nibbles. */
	status = task_display_lcd_write_nibble(0x30u, 0u);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}
	vTaskDelay(TASK_DISPLAY_INIT_LONG_WAIT);

	status = task_display_lcd_write_nibble(0x30u, 0u);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}
	vTaskDelay(TASK_DISPLAY_INIT_SHORT_WAIT);

	status = task_display_lcd_write_nibble(0x30u, 0u);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}
	vTaskDelay(TASK_DISPLAY_INIT_SHORT_WAIT);

	/* Select the 4-bit interface. */
	status = task_display_lcd_write_nibble(0x20u, 0u);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}
	vTaskDelay(TASK_DISPLAY_INIT_SHORT_WAIT);

	/* Configure two lines, 5 x 8 character font and the display operating mode. */
	status = task_display_lcd_write_byte(TASK_DISPLAY_LCD_FUNCTION_SET, false);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}

	status = task_display_lcd_write_byte(TASK_DISPLAY_LCD_DISPLAY_OFF, false);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}

	status = task_display_lcd_clear();
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}

	status = task_display_lcd_write_byte(TASK_DISPLAY_LCD_ENTRY_MODE, false);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}

	return task_display_lcd_write_byte(TASK_DISPLAY_LCD_DISPLAY_ON, false);
}

static i2c_driver_status_t task_display_lcd_clear(void)
{
	/* Declare & Initialize Function variables */
	i2c_driver_status_t status;

	/* Clear DDRAM and wait for the longer clear-display execution time. */
	status = task_display_lcd_write_byte(TASK_DISPLAY_LCD_CLEAR, false);

	if (I2C_DRIVER_STATUS_OK == status)
	{
		vTaskDelay(TASK_DISPLAY_CLEAR_WAIT);
	}

	return status;
}

static i2c_driver_status_t task_display_lcd_write_line(uint8_t line,
													const char *p_text)
{
	/* Declare & Initialize Function variables */
	uint8_t index;
	uint8_t ddram_address;
	uint8_t character;
	i2c_driver_status_t status;

	/* Validate the requested line and source string. */
	if ((NULL == p_text) || (1u > line) || (4u < line))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	/* Select the first DDRAM address corresponding to the requested line. */
	switch (line)
	{
		case 1u:
			ddram_address = TASK_DISPLAY_LCD_LINE_1_ADDR;
			break;

		case 2u:
			ddram_address = TASK_DISPLAY_LCD_LINE_2_ADDR;
			break;

		case 3u:
			ddram_address = TASK_DISPLAY_LCD_LINE_3_ADDR;
			break;

		case 4u:
		default:
			ddram_address = TASK_DISPLAY_LCD_LINE_4_ADDR;
			break;
	}

	status = task_display_lcd_write_byte((uint8_t)(TASK_DISPLAY_LCD_SET_DDRAM |
												 ddram_address),
									 false);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}

	/* Write exactly 20 positions and pad unused characters with spaces. */
	for (index = 0u; index < TASK_DISPLAY_LINE_LENGTH; index++)
	{
		character = ('\0' != p_text[index]) ? (uint8_t)p_text[index] : (uint8_t)' ';

		status = task_display_lcd_write_byte(character, true);
		if (I2C_DRIVER_STATUS_OK != status)
		{
			return status;
		}
	}

	return I2C_DRIVER_STATUS_OK;
}

static i2c_driver_status_t task_display_lcd_write_byte(uint8_t value,
													 bool is_data)
{
	/* Declare & Initialize Function variables */
	uint8_t control;
	i2c_driver_status_t status;

	/* RS selects data or instruction; RW remains low because this activity is TX only. */
	control = (true == is_data) ? TASK_DISPLAY_PCF8574_RS : 0u;

	/* Send the high nibble first and then the low nibble. */
	status = task_display_lcd_write_nibble((uint8_t)(value & 0xF0u), control);
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}

	status = task_display_lcd_write_nibble((uint8_t)(value << 4u), control);
	if (I2C_DRIVER_STATUS_OK == status)
	{
		/* The delay exceeds the normal 37 us instruction execution time. */
		vTaskDelay(TASK_DISPLAY_INSTRUCTION_WAIT);
	}

	return status;
}

static i2c_driver_status_t task_display_lcd_write_nibble(uint8_t nibble,
													   uint8_t control)
{
	/* Declare & Initialize Function variables */
	uint8_t pcf8574_data;
	i2c_driver_status_t status;

	/* Place DB7..DB4 and the control signals on the PCF8574 output port. */
	pcf8574_data = (uint8_t)((nibble & TASK_DISPLAY_PCF8574_DATA_MASK) |
								(control & (TASK_DISPLAY_PCF8574_RS |
											TASK_DISPLAY_PCF8574_RW)) |
								TASK_DISPLAY_PCF8574_BL);

	/* Generate the LCD enable pulse using two serialized I2C transmissions. */
	status = task_display_pcf8574_write((uint8_t)(pcf8574_data |
												 TASK_DISPLAY_PCF8574_EN));
	if (I2C_DRIVER_STATUS_OK != status)
	{
		return status;
	}

	return task_display_pcf8574_write((uint8_t)(pcf8574_data &
												  (uint8_t)(~TASK_DISPLAY_PCF8574_EN)));
}

static i2c_driver_status_t task_display_pcf8574_write(uint8_t value)
{
	/* Declare & Initialize Function variables */
	uint8_t pcf8574_data;

	/* Keep the transmitted byte valid until the gatekeeper completes polling. */
	pcf8574_data = value;

	return i2c_driver_transmit(TASK_DISPLAY_PCF8574_ADDRESS,
								&pcf8574_data,
								sizeof(pcf8574_data),
								TASK_DISPLAY_I2C_TIMEOUT,
								TASK_DISPLAY_QUEUE_WAIT);
}

/********************** end of file ******************************************/
