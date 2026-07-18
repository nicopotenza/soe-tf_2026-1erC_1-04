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
#include "task_test.h"
#include "task_display.h"
#include "task_eeprom.h"
#include "task_i2c_gatekeeper.h"
#include "i2c_driver.h"

/********************** macros and definitions *******************************/
#define G_TASK_TEST_CNT_INI				0ul

#define TASK_TEST_DEL_START				(pdMS_TO_TICKS(1000ul))
#define TASK_TEST_QUEUE_WAIT			(pdMS_TO_TICKS(100ul))
#define TASK_TEST_COMPLETION_WAIT		(pdMS_TO_TICKS(5000ul))

#define TASK_TEST_EEPROM_ADDRESS		0x0000u
#define TASK_TEST_EEPROM_PATTERN_BASE	0xA0u
#define TASK_TEST_EEPROM_DEVICE_ADDRESS_BASE	0x50u

#define TASK_TEST_DISPLAY_CMD_EXPECTED	5ul
#define TASK_TEST_EEPROM_CMD_EXPECTED	1ul
#define TASK_TEST_I2C_TX_EXPECTED		366ul
#define TASK_TEST_I2C_RX_EXPECTED		1ul
#define TASK_TEST_I2C_TOTAL_EXPECTED	367ul

#define TASK_TEST_I2C_DMA_START_EXPECTED	367ul
#define TASK_TEST_I2C_TX_DMA_EXPECTED		366ul
#define TASK_TEST_I2C_RX_DMA_EXPECTED		0ul
#define TASK_TEST_I2C_MEM_RX_DMA_EXPECTED	1ul

#define TASK_TEST_DISPLAY_LINE_1		"    ACTIVIDAD 12    "
#define TASK_TEST_DISPLAY_LINE_2		" DEVICE DRIVER - RX "
#define TASK_TEST_DISPLAY_LINE_3		"        DMA         "
#define TASK_TEST_DISPLAY_LINE_4		"  GATEKEEPER TASK   "

#define TASK_TEST_REPORT_SEPARATOR		"===================================================="
#define TASK_TEST_REPORT_SUBSEPARATOR	"----------------------------------------------------"

#define TASK_TEST_HEAP_MINIMUM_FREE_BYTES	256u
#define TASK_TEST_STACK_MINIMUM_FREE_WORDS	32u

#define TASK_TEST_CPU_MAX_TASKS                 8u

#define TASK_TEST_CPU_DEVICE_ADDRESS            0x27u
#define TASK_TEST_CPU_IDLE_OUTPUT               0x08u

#define TASK_TEST_CPU_TRANSFER_TIMEOUT          100ul
#define TASK_TEST_CPU_QUEUE_WAIT                (pdMS_TO_TICKS(100ul))

#define TASK_TEST_CPU_SHORT_TRANSACTIONS        1000ul
#define TASK_TEST_CPU_SHORT_LENGTH              1u

#define TASK_TEST_CPU_BLOCK_TRANSACTIONS        100ul
#define TASK_TEST_CPU_BLOCK_LENGTH              32u

#define TASK_TEST_CPU_PERCENT_SCALE             10000ul
#define TASK_TEST_CPU_IDLE_REFERENCE_MS         200ul

#define TASK_TEST_BURST_TRANSACTIONS             4ul
#define TASK_TEST_BURST_LENGTH                   32u

#define TASK_TEST_RX_GUARD_PRE                    0x5Au
#define TASK_TEST_RX_GUARD_POST                   0xA5u

/********************** internal data declaration ****************************/
typedef struct
{
	uint32_t completion_bits;
	uint32_t elapsed_ms;

	UBaseType_t queue_display_pending;
	UBaseType_t queue_eeprom_pending;
	UBaseType_t queue_i2c_pending;

	size_t heap_free_now;
	size_t heap_minimum_ever_free;

	UBaseType_t stack_test_free;
	UBaseType_t stack_display_free;
	UBaseType_t stack_eeprom_free;
	UBaseType_t stack_gatekeeper_free;

	bool completion_ok;
	bool display_ok;
	bool eeprom_ok;
	bool eeprom_readback_ok;
	bool rx_data_ok;
	bool rx_guard_ok;
	bool rx_argument_validation_ok;
	bool i2c_ok;
	bool queues_ok;
	bool heap_ok;
	bool stacks_ok;
	bool final_ok;
} task_test_report_t;

typedef struct
{
	uint32_t total_runtime;
	uint32_t tasks_runtime_sum;

	uint32_t idle_runtime;
	uint32_t test_runtime;
	uint32_t display_runtime;
	uint32_t eeprom_runtime;
	uint32_t gatekeeper_runtime;
} task_test_cpu_snapshot_t;

typedef struct
{
	uint32_t transactions_requested;
	uint32_t transactions_successful;
	uint32_t transactions_errors;

	uint16_t payload_length;
	uint32_t elapsed_ms;

	uint32_t total_runtime;
	uint32_t tasks_runtime_sum;

	uint32_t idle_runtime;
	uint32_t test_runtime;
	uint32_t display_runtime;
	uint32_t eeprom_runtime;
	uint32_t gatekeeper_runtime;

	uint32_t idle_hook_count;

	uint32_t cpu_idle_x100;
	uint32_t cpu_busy_x100;
	uint32_t cpu_idle_hook_x100;
	uint32_t cpu_busy_hook_x100;
	uint32_t throughput_x100;

	bool idle_hook_valid;
	bool data_valid;
	bool valid;
} task_test_cpu_report_t;

typedef struct
{
	uint32_t transactions_requested;
	uint32_t transactions_successful;
	uint32_t transactions_errors;
	uint32_t gatekeeper_completed;
	uint32_t rx_dma_completed;

	uint16_t payload_length;

	uint32_t producer_submit_us;
	uint32_t total_completion_us;

	bool producer_released_early;
	bool data_valid;
	bool valid;
} task_test_burst_report_t;

/********************** internal functions declaration ***********************/
static void task_test_send_display_commands(void);
static void task_test_send_eeprom_command(void);
static void task_test_run_rx_functional_tests(void);
static bool task_test_rx_argument_validation(void);
static bool task_test_prepare_pcf8574_read(uint8_t *p_reference_value);
static bool task_test_buffer_is_value(const uint8_t *p_buffer,
									 uint16_t length,
									 uint8_t value);
static bool task_test_wait_for_completion(uint32_t *p_completion_bits);
static void task_test_collect_report(uint32_t completion_bits,
									 TickType_t elapsed_ticks);
static void task_test_print_report_body(void);
static void task_test_print_report_footer(void);
static const char *task_test_result_text(bool result);
static uint32_t task_test_ticks_to_ms(TickType_t ticks);

static bool task_test_cpu_calibrate_idle_hook(void);

static bool task_test_cpu_take_snapshot(
	task_test_cpu_snapshot_t *p_snapshot);

static void task_test_cpu_run(
	uint32_t transactions,
	uint16_t payload_length,
	task_test_cpu_report_t *p_report);

static void task_test_cpu_print_report(
	const char *p_title,
	const task_test_cpu_report_t *p_report);

static void task_test_burst_run(
	task_test_burst_report_t *p_report);

static void task_test_burst_print_report(
	const task_test_burst_report_t *p_report);

static uint32_t task_test_cycles_to_us(
	uint32_t cycles);

static uint32_t task_test_cpu_percent_x100(
	uint32_t part,
	uint32_t total);

/********************** internal data definition *****************************/
const char *p_task_test_cmd_queued	= "   ==> Test commands queued";

static task_test_report_t task_test_report;

static TaskStatus_t
	task_test_cpu_task_status[TASK_TEST_CPU_MAX_TASKS];

static uint8_t
	task_test_cpu_payload[TASK_TEST_CPU_BLOCK_LENGTH];

static uint8_t
	task_test_rx_expected[TASK_EEPROM_TEST_DATA_LENGTH];

static uint8_t
	task_test_rx_guarded[TASK_EEPROM_TEST_DATA_LENGTH + 2u];

static task_test_cpu_report_t
	task_test_cpu_short_report;

static task_test_cpu_report_t
	task_test_cpu_block_report;

static uint8_t
	task_test_burst_payload[TASK_TEST_BURST_TRANSACTIONS][TASK_TEST_BURST_LENGTH];

static task_test_burst_report_t
	task_test_burst_report;

static uint32_t task_test_cpu_idle_reference_count;
static uint32_t task_test_cpu_idle_reference_ms;

/********************** external data declaration ****************************/
uint32_t g_task_test_cnt;

/********************** external functions definition ************************/
/* Task thread */
void task_test(void *parameters)
{
	/* Declare & Initialize Task Function variables */
	bool completion_received;
	uint32_t completion_bits;
	TickType_t test_start_tick;
	TickType_t test_end_tick;

	(void)parameters;
	g_task_test_cnt = G_TASK_TEST_CNT_INI;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* Wait until display, EEPROM and gatekeeper tasks are initialized and blocked. */
	vTaskDelay(TASK_TEST_DEL_START);

	/* Update Task Counter */
	g_task_test_cnt++;

	/* Clear any stale notification state before starting the one-shot test. */
	(void)xTaskNotifyStateClear(NULL);
	completion_bits = 0ul;
	test_start_tick = xTaskGetTickCount();

	/* Send initial test commands to both device tasks. */
	task_test_send_display_commands();
	task_test_send_eeprom_command();

	/* Print out: Test commands queued */
	LOGGER_INFO(p_task_test_cmd_queued);

	/* Wait until display output and EEPROM pattern preparation are complete. */
	completion_received = task_test_wait_for_completion(&completion_bits);

	/*
	 * Run the Activity 12 reception-specific functional checks. The EEPROM
	 * pattern was prepared before this point and the readback is part of the
	 * functional test, not of the later CPU benchmarks.
	 */
	task_test_run_rx_functional_tests();

	test_end_tick = xTaskGetTickCount();

	/* Collect all measurements before printing the automatic report. */
	task_test_collect_report(completion_bits,
							 (TickType_t)(test_end_tick - test_start_tick));

	if (false == completion_received)
	{
		task_test_report.completion_ok = false;
	}

	/* Print report body after all timed transfers are complete. */
	task_test_print_report_body();

	/* Capture Task Test stack usage after the longest report-printing path. */
	task_test_report.stack_test_free = uxTaskGetStackHighWaterMark(h_task_test);
	task_test_report.stacks_ok =
		((TASK_TEST_STACK_MINIMUM_FREE_WORDS <= task_test_report.stack_test_free) &&
		 (TASK_TEST_STACK_MINIMUM_FREE_WORDS <= task_test_report.stack_display_free) &&
		 (TASK_TEST_STACK_MINIMUM_FREE_WORDS <= task_test_report.stack_eeprom_free) &&
		 (TASK_TEST_STACK_MINIMUM_FREE_WORDS <= task_test_report.stack_gatekeeper_free));

	task_test_report.final_ok = (task_test_report.completion_ok &&
								 task_test_report.display_ok &&
								 task_test_report.eeprom_ok &&
								 task_test_report.eeprom_readback_ok &&
								 task_test_report.rx_data_ok &&
								 task_test_report.rx_guard_ok &&
								 task_test_report.rx_argument_validation_ok &&
								 task_test_report.i2c_ok &&
								 task_test_report.queues_ok &&
								 task_test_report.heap_ok &&
								 task_test_report.stacks_ok);

	task_test_print_report_footer();

	/*
	 * Calibrate the Idle Hook with all application tasks already blocked.
	 * No logging is performed during the calibration interval.
	 */
	(void)task_test_cpu_calibrate_idle_hook();

	/* Run two CPU benchmarks after the functional report is already closed. */
	task_test_cpu_run(
		TASK_TEST_CPU_SHORT_TRANSACTIONS,
		TASK_TEST_CPU_SHORT_LENGTH,
		&task_test_cpu_short_report);

	task_test_cpu_run(
		TASK_TEST_CPU_BLOCK_TRANSACTIONS,
		TASK_TEST_CPU_BLOCK_LENGTH,
		&task_test_cpu_block_report);

	/*
	 * Optional breakpoint:
	 * Both benchmark reports contain valid values from this point.
	 */
	task_test_cpu_print_report(
		"1 BYTE",
		&task_test_cpu_short_report);

	task_test_cpu_print_report(
		"32 BYTES",
		&task_test_cpu_block_report);

	/*
	 * Run the four-block burst test after the CPU benchmarks.
	 * Activity 12 keeps the public API synchronous, so Task Test remains
	 * blocked until each DMA-backed transfer is completed by the Gatekeeper.
	 */
	task_test_burst_run(
		&task_test_burst_report);

	task_test_burst_print_report(
		&task_test_burst_report);

	/* Suspend this one-shot test task after printing the validation report. */
	vTaskSuspend(NULL);

	/* The task must never reach this infinite loop while it remains suspended. */
	for (;;)
	{
	}
}

/********************** internal functions definition ************************/
static void task_test_send_display_commands(void)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	task_display_cmd_t command = {0};

	/* Send display initialization command. */
	command.id = TASK_DISPLAY_CMD_INIT;
	result = xQueueSendToBack(h_queue_display, &command, TASK_TEST_QUEUE_WAIT);
	configASSERT(pdPASS == result);

	/* Send first display line. */
	command.id = TASK_DISPLAY_CMD_WRITE_LINE_1;
	(void)strncpy(command.text, TASK_TEST_DISPLAY_LINE_1, TASK_DISPLAY_LINE_LENGTH);
	command.text[TASK_DISPLAY_LINE_LENGTH] = '\0';
	result = xQueueSendToBack(h_queue_display, &command, TASK_TEST_QUEUE_WAIT);
	configASSERT(pdPASS == result);

	/* Send second display line. */
	command.id = TASK_DISPLAY_CMD_WRITE_LINE_2;
	(void)strncpy(command.text, TASK_TEST_DISPLAY_LINE_2, TASK_DISPLAY_LINE_LENGTH);
	command.text[TASK_DISPLAY_LINE_LENGTH] = '\0';
	result = xQueueSendToBack(h_queue_display, &command, TASK_TEST_QUEUE_WAIT);
	configASSERT(pdPASS == result);

	/* Send third display line. */
	command.id = TASK_DISPLAY_CMD_WRITE_LINE_3;
	(void)strncpy(command.text, TASK_TEST_DISPLAY_LINE_3, TASK_DISPLAY_LINE_LENGTH);
	command.text[TASK_DISPLAY_LINE_LENGTH] = '\0';
	result = xQueueSendToBack(h_queue_display, &command, TASK_TEST_QUEUE_WAIT);
	configASSERT(pdPASS == result);

	/* Send fourth display line. */
	command.id = TASK_DISPLAY_CMD_WRITE_LINE_4;
	(void)strncpy(command.text, TASK_TEST_DISPLAY_LINE_4, TASK_DISPLAY_LINE_LENGTH);
	command.text[TASK_DISPLAY_LINE_LENGTH] = '\0';
	result = xQueueSendToBack(h_queue_display, &command, TASK_TEST_QUEUE_WAIT);
	configASSERT(pdPASS == result);
}

static void task_test_send_eeprom_command(void)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint32_t index;
	task_eeprom_cmd_t command = {0};

	/* Prepare the 32-byte known pattern used by the RX readback test. */
	command.id = TASK_EEPROM_CMD_PREPARE_RX_TEST;
	command.memory_address = TASK_TEST_EEPROM_ADDRESS;
	command.length = TASK_EEPROM_TEST_DATA_LENGTH;

	for (index = 0ul; index < TASK_EEPROM_TEST_DATA_LENGTH; index++)
	{
		command.data[index] = (uint8_t)(TASK_TEST_EEPROM_PATTERN_BASE + index);
	}

	/* Send EEPROM RX-test preparation command. */
	result = xQueueSendToBack(h_queue_eeprom, &command, TASK_TEST_QUEUE_WAIT);
	configASSERT(pdPASS == result);
}

static void task_test_run_rx_functional_tests(void)
{
	/* Declare & Initialize Function variables */
	uint8_t device_address;
	uint32_t index;
	i2c_driver_status_t status;

	for (index = 0ul;
		 index < TASK_EEPROM_TEST_DATA_LENGTH;
		 index++)
	{
		task_test_rx_expected[index] =
			(uint8_t)(TASK_TEST_EEPROM_PATTERN_BASE + index);
	}

	(void)memset(task_test_rx_guarded,
				 0,
				 sizeof(task_test_rx_guarded));

	task_test_rx_guarded[0] =
		TASK_TEST_RX_GUARD_PRE;

	task_test_rx_guarded[TASK_EEPROM_TEST_DATA_LENGTH + 1u] =
		TASK_TEST_RX_GUARD_POST;

	device_address =
		TASK_TEST_EEPROM_DEVICE_ADDRESS_BASE;

	/*
	 * A DMA-backed memory read performs the EEPROM random-read address phase
	 * followed by the known-length reception.
	 */
	status = i2c_driver_memory_read(
		device_address,
		TASK_TEST_EEPROM_ADDRESS,
		&task_test_rx_guarded[1],
		TASK_EEPROM_TEST_DATA_LENGTH,
		TASK_TEST_CPU_TRANSFER_TIMEOUT,
		TASK_TEST_QUEUE_WAIT);

	task_test_report.rx_data_ok =
		((I2C_DRIVER_STATUS_OK == status) &&
		 (0 == memcmp(&task_test_rx_guarded[1],
					  task_test_rx_expected,
					  TASK_EEPROM_TEST_DATA_LENGTH)));

	task_test_report.rx_guard_ok =
		((TASK_TEST_RX_GUARD_PRE ==
		  task_test_rx_guarded[0]) &&
		 (TASK_TEST_RX_GUARD_POST ==
		  task_test_rx_guarded[TASK_EEPROM_TEST_DATA_LENGTH + 1u]));

	task_test_report.eeprom_readback_ok =
		((I2C_DRIVER_STATUS_OK == status) &&
		 task_test_report.rx_data_ok &&
		 task_test_report.rx_guard_ok);

	/*
	 * Print the received data only when the EEPROM readback fails.
	 * This diagnostic is intentionally outside the measured CPU benchmarks.
	 */
	if (false == task_test_report.eeprom_readback_ok)
	{
		LOGGER_INFO("   ==> EEPROM RX readback mismatch - Status = %u",
					(unsigned int)status);

		for (index = 0ul;
			 index < TASK_EEPROM_TEST_DATA_LENGTH;
			 index++)
		{
			LOGGER_INFO("   ==> RX[%02lu] Expected = 0x%02X, Received = 0x%02X%s",
						(unsigned long)index,
						(unsigned int)task_test_rx_expected[index],
						(unsigned int)task_test_rx_guarded[index + 1u],
						(task_test_rx_expected[index] !=
						 task_test_rx_guarded[index + 1u]) ?
						"  <-- MISMATCH" : "");
		}

		LOGGER_INFO("   ==> RX guard PRE  = 0x%02X (Expected = 0x%02X)",
					(unsigned int)task_test_rx_guarded[0],
					(unsigned int)TASK_TEST_RX_GUARD_PRE);

		LOGGER_INFO("   ==> RX guard POST = 0x%02X (Expected = 0x%02X)",
					(unsigned int)
					task_test_rx_guarded[TASK_EEPROM_TEST_DATA_LENGTH + 1u],
					(unsigned int)TASK_TEST_RX_GUARD_POST);
	}

	task_test_report.rx_argument_validation_ok =
		task_test_rx_argument_validation();
}

static bool task_test_rx_argument_validation(void)
{
	/* Declare & Initialize Function variables */
	uint8_t data;
	i2c_driver_status_t null_status;
	i2c_driver_status_t zero_length_status;

	data = 0u;

	null_status = i2c_driver_receive(
		TASK_TEST_CPU_DEVICE_ADDRESS,
		NULL,
		1u,
		TASK_TEST_CPU_TRANSFER_TIMEOUT,
		TASK_TEST_CPU_QUEUE_WAIT);

	zero_length_status = i2c_driver_receive(
		TASK_TEST_CPU_DEVICE_ADDRESS,
		&data,
		0u,
		TASK_TEST_CPU_TRANSFER_TIMEOUT,
		TASK_TEST_CPU_QUEUE_WAIT);

	return
		((I2C_DRIVER_STATUS_INVALID_ARGUMENT == null_status) &&
		 (I2C_DRIVER_STATUS_INVALID_ARGUMENT == zero_length_status));
}

static bool task_test_prepare_pcf8574_read(uint8_t *p_reference_value)
{
	/* Declare & Initialize Function variables */
	uint8_t pcf8574_data;
	i2c_driver_status_t status;

	if (NULL == p_reference_value)
	{
		return false;
	}

	/*
	 * Set the PCF8574 port to the same 0x08 idle value used in the TX tests:
	 * EN, RW and RS low; backlight output high. The actual port value is then
	 * read once and used as the reference for the benchmark data check. Both
	 * operations are performed outside the measured RX interval.
	 */
	pcf8574_data = TASK_TEST_CPU_IDLE_OUTPUT;

	status = i2c_driver_transmit(
		TASK_TEST_CPU_DEVICE_ADDRESS,
		&pcf8574_data,
		sizeof(pcf8574_data),
		TASK_TEST_CPU_TRANSFER_TIMEOUT,
		TASK_TEST_CPU_QUEUE_WAIT);

	if (I2C_DRIVER_STATUS_OK != status)
	{
		return false;
	}

	status = i2c_driver_receive(
		TASK_TEST_CPU_DEVICE_ADDRESS,
		p_reference_value,
		1u,
		TASK_TEST_CPU_TRANSFER_TIMEOUT,
		TASK_TEST_CPU_QUEUE_WAIT);

	return (I2C_DRIVER_STATUS_OK == status);
}

static bool task_test_buffer_is_value(const uint8_t *p_buffer,
									 uint16_t length,
									 uint8_t value)
{
	/* Declare & Initialize Function variables */
	uint16_t index;

	if ((NULL == p_buffer) ||
		(0u == length))
	{
		return false;
	}

	for (index = 0u;
		 index < length;
		 index++)
	{
		if (value != p_buffer[index])
		{
			return false;
		}
	}

	return true;
}

static bool task_test_wait_for_completion(uint32_t *p_completion_bits)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint32_t completed_bits;
	uint32_t notification_value;
	TickType_t elapsed_ticks;
	TickType_t remaining_ticks;
	TickType_t wait_start_tick;

	if (NULL == p_completion_bits)
	{
		return false;
	}

	completed_bits = 0ul;
	wait_start_tick = xTaskGetTickCount();

	while (TASK_TEST_NOTIFICATION_ALL_DONE !=
		   (completed_bits & TASK_TEST_NOTIFICATION_ALL_DONE))
	{
		elapsed_ticks = (TickType_t)(xTaskGetTickCount() - wait_start_tick);

		if (elapsed_ticks >= TASK_TEST_COMPLETION_WAIT)
		{
			*p_completion_bits = completed_bits;
			return false;
		}

		remaining_ticks = (TickType_t)(TASK_TEST_COMPLETION_WAIT - elapsed_ticks);

		result = xTaskNotifyWait(0ul,
							 TASK_TEST_NOTIFICATION_ALL_DONE,
							 &notification_value,
							 remaining_ticks);

		if (pdTRUE != result)
		{
			*p_completion_bits = completed_bits;
			return false;
		}

		completed_bits |= notification_value;
	}

	*p_completion_bits = completed_bits;
	return true;
}

static void task_test_collect_report(uint32_t completion_bits,
									 TickType_t elapsed_ticks)
{
	/* Collect functional completion information. */
	task_test_report.completion_bits = completion_bits;
	task_test_report.elapsed_ms = task_test_ticks_to_ms(elapsed_ticks);
	task_test_report.completion_ok =
		(TASK_TEST_NOTIFICATION_ALL_DONE ==
		 (completion_bits & TASK_TEST_NOTIFICATION_ALL_DONE));

	/* Validate device-task command processing. */
	task_test_report.display_ok =
		((TASK_TEST_DISPLAY_CMD_EXPECTED == g_task_display_cnt) &&
		 (TASK_TEST_DISPLAY_CMD_EXPECTED == g_task_display_ok_cnt) &&
		 (0ul == g_task_display_error_cnt));

	task_test_report.eeprom_ok =
		((TASK_TEST_EEPROM_CMD_EXPECTED == g_task_eeprom_cnt) &&
		 (TASK_TEST_EEPROM_CMD_EXPECTED == g_task_eeprom_ok_cnt) &&
		 (0ul == g_task_eeprom_error_cnt));

	/* Validate Activity 12 DMA-backed preparation and reception. */
	task_test_report.i2c_ok =
		((TASK_TEST_I2C_TOTAL_EXPECTED == g_task_i2c_gatekeeper_cnt) &&
		 (TASK_TEST_I2C_TOTAL_EXPECTED == g_task_i2c_gatekeeper_ok_cnt) &&
		 (0ul == g_task_i2c_gatekeeper_error_cnt) &&
		 (0ul == g_task_i2c_gatekeeper_timeout_cnt) &&
		 (TASK_TEST_I2C_TX_EXPECTED == g_task_i2c_gatekeeper_tx_cnt) &&
		 (TASK_TEST_I2C_RX_EXPECTED == g_task_i2c_gatekeeper_rx_cnt) &&
		 (TASK_TEST_I2C_DMA_START_EXPECTED ==
		  g_task_i2c_gatekeeper_dma_start_cnt) &&
		 (TASK_TEST_I2C_TX_DMA_EXPECTED ==
		  g_task_i2c_gatekeeper_tx_dma_cplt_cnt) &&
		 (TASK_TEST_I2C_RX_DMA_EXPECTED ==
		  g_task_i2c_gatekeeper_rx_dma_cplt_cnt) &&
		 (TASK_TEST_I2C_MEM_RX_DMA_EXPECTED ==
		  g_task_i2c_gatekeeper_mem_rx_dma_cplt_cnt) &&
		 (0ul == g_task_i2c_gatekeeper_error_isr_cnt));

	/* Read pending items after both device completion notifications. */
	task_test_report.queue_display_pending = uxQueueMessagesWaiting(h_queue_display);
	task_test_report.queue_eeprom_pending = uxQueueMessagesWaiting(h_queue_eeprom);
	task_test_report.queue_i2c_pending = uxQueueMessagesWaiting(h_queue_i2c_driver);
	task_test_report.queues_ok =
		((0u == task_test_report.queue_display_pending) &&
		 (0u == task_test_report.queue_eeprom_pending) &&
		 (0u == task_test_report.queue_i2c_pending));

	/* Read current and worst-case dynamic heap availability. */
	task_test_report.heap_free_now = xPortGetFreeHeapSize();
	task_test_report.heap_minimum_ever_free = xPortGetMinimumEverFreeHeapSize();
	task_test_report.heap_ok =
		((TASK_TEST_HEAP_MINIMUM_FREE_BYTES <= task_test_report.heap_free_now) &&
		 (TASK_TEST_HEAP_MINIMUM_FREE_BYTES <= task_test_report.heap_minimum_ever_free));

	/* Read stack high-water marks for the tasks that completed the test. */
	task_test_report.stack_test_free = 0u;
	task_test_report.stack_display_free = uxTaskGetStackHighWaterMark(h_task_display);
	task_test_report.stack_eeprom_free = uxTaskGetStackHighWaterMark(h_task_eeprom);
	task_test_report.stack_gatekeeper_free = uxTaskGetStackHighWaterMark(h_task_i2c_gatekeeper);
	task_test_report.stacks_ok = false;
	task_test_report.final_ok = false;
}

static void task_test_print_report_body(void)
{
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" DEVICE DRIVER TEST REPORT");
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" Activity ....................... 12");
	LOGGER_INFO(" Operation ...................... RECEPTION");
	LOGGER_INFO(" Transfer mode .................. DMA");
	LOGGER_INFO(" Receive length ................. KNOWN");
	LOGGER_INFO(" Memory pool .................... NO");
	LOGGER_INFO(" Synchronization ................ GATEKEEPER TASK");
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(" Completion notification ........ %s",
				task_test_result_text(task_test_report.completion_ok));
	LOGGER_INFO(" LCD command sequence ........... %s",
				task_test_result_text(task_test_report.display_ok));
	LOGGER_INFO(" EEPROM pattern preparation ..... %s",
				task_test_result_text(task_test_report.eeprom_ok));
	LOGGER_INFO(" EEPROM 32-byte readback ........ %s",
				task_test_result_text(task_test_report.eeprom_readback_ok));
	LOGGER_INFO(" RX data comparison ............. %s",
				task_test_result_text(task_test_report.rx_data_ok));
	LOGGER_INFO(" RX buffer guard bytes .......... %s",
				task_test_result_text(task_test_report.rx_guard_ok));
	LOGGER_INFO(" RX invalid arguments ........... %s",
				task_test_result_text(task_test_report.rx_argument_validation_ok));
	LOGGER_INFO(" I2C DMA reception .............. %s",
				task_test_result_text(task_test_report.i2c_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(" Display commands ............... %lu / %lu",
				(unsigned long)g_task_display_cnt,
				(unsigned long)TASK_TEST_DISPLAY_CMD_EXPECTED);
	LOGGER_INFO(" Display successful ............. %lu",
				(unsigned long)g_task_display_ok_cnt);
	LOGGER_INFO(" Display errors ................. %lu",
				(unsigned long)g_task_display_error_cnt);
	LOGGER_INFO(" EEPROM commands ................ %lu / %lu",
				(unsigned long)g_task_eeprom_cnt,
				(unsigned long)TASK_TEST_EEPROM_CMD_EXPECTED);
	LOGGER_INFO(" EEPROM successful .............. %lu",
				(unsigned long)g_task_eeprom_ok_cnt);
	LOGGER_INFO(" EEPROM errors .................. %lu",
				(unsigned long)g_task_eeprom_error_cnt);
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(" I2C transactions ............... %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_cnt,
				(unsigned long)TASK_TEST_I2C_TOTAL_EXPECTED);
	LOGGER_INFO(" I2C successful ................. %lu",
				(unsigned long)g_task_i2c_gatekeeper_ok_cnt);
	LOGGER_INFO(" I2C errors ..................... %lu",
				(unsigned long)g_task_i2c_gatekeeper_error_cnt);
	LOGGER_INFO(" I2C TX preparation ............. %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_tx_cnt,
				(unsigned long)TASK_TEST_I2C_TX_EXPECTED);
	LOGGER_INFO(" I2C RX known-length ............ %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_rx_cnt,
				(unsigned long)TASK_TEST_I2C_RX_EXPECTED);
	LOGGER_INFO(" DMA starts ..................... %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_dma_start_cnt,
				(unsigned long)TASK_TEST_I2C_DMA_START_EXPECTED);
	LOGGER_INFO(" TX DMA callbacks ............... %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_tx_dma_cplt_cnt,
				(unsigned long)TASK_TEST_I2C_TX_DMA_EXPECTED);
	LOGGER_INFO(" RX DMA callbacks ............... %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_rx_dma_cplt_cnt,
				(unsigned long)TASK_TEST_I2C_RX_DMA_EXPECTED);
	LOGGER_INFO(" MEM RX DMA callbacks ........... %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_mem_rx_dma_cplt_cnt,
				(unsigned long)TASK_TEST_I2C_MEM_RX_DMA_EXPECTED);
	LOGGER_INFO(" I2C/DMA errors ................. %lu",
				(unsigned long)g_task_i2c_gatekeeper_error_isr_cnt);
	LOGGER_INFO(" I2C transfer timeouts .......... %lu",
				(unsigned long)g_task_i2c_gatekeeper_timeout_cnt);
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(" Display queue pending .......... %lu",
				(unsigned long)task_test_report.queue_display_pending);
	LOGGER_INFO(" EEPROM queue pending ........... %lu",
				(unsigned long)task_test_report.queue_eeprom_pending);
	LOGGER_INFO(" I2C queue pending .............. %lu",
				(unsigned long)task_test_report.queue_i2c_pending);
	LOGGER_INFO(" All queues empty ............... %s",
				task_test_result_text(task_test_report.queues_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(" Heap configured ................ %lu bytes",
				(unsigned long)configTOTAL_HEAP_SIZE);
	LOGGER_INFO(" Heap free now .................. %lu bytes",
				(unsigned long)task_test_report.heap_free_now);
	LOGGER_INFO(" Heap minimum ever free ......... %lu bytes",
				(unsigned long)task_test_report.heap_minimum_ever_free);
	LOGGER_INFO(" Heap minimum required .......... %lu bytes",
				(unsigned long)TASK_TEST_HEAP_MINIMUM_FREE_BYTES);
	LOGGER_INFO(" Heap margin valid .............. %s",
				task_test_result_text(task_test_report.heap_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(" Stack Display minimum free ..... %lu words",
				(unsigned long)task_test_report.stack_display_free);
	LOGGER_INFO(" Stack EEPROM minimum free ...... %lu words",
				(unsigned long)task_test_report.stack_eeprom_free);
	LOGGER_INFO(" Stack Gatekeeper minimum free .. %lu words",
				(unsigned long)task_test_report.stack_gatekeeper_free);
}

static void task_test_print_report_footer(void)
{
	/* Print Task Test stack after the report body exercised the longest path. */
	LOGGER_INFO(" Stack Test minimum free ........ %lu words",
				(unsigned long)task_test_report.stack_test_free);
	LOGGER_INFO(" Stack minimum required ......... %lu words",
				(unsigned long)TASK_TEST_STACK_MINIMUM_FREE_WORDS);
	LOGGER_INFO(" Stack margins valid ............ %s",
				task_test_result_text(task_test_report.stacks_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	/* Print timing and final result. */
	LOGGER_INFO(" Functional test time ........... %lu ms",
				(unsigned long)task_test_report.elapsed_ms);
	LOGGER_INFO(" Build Flash/RAM ................ SEE BUILD CONSOLE");
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);
	LOGGER_INFO(" FINAL RESULT ................... %s",
				task_test_result_text(task_test_report.final_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
}

static bool task_test_cpu_calibrate_idle_hook(void)
{
	/* Declare & Initialize Function variables */
	uint32_t idle_start;
	uint32_t idle_end;

	TickType_t tick_start;
	TickType_t tick_end;

	idle_start = g_task_idle_cnt;
	tick_start = xTaskGetTickCount();

	/*
	 * Task Test remains blocked during calibration.
	 * Display, EEPROM and Gatekeeper are already blocked.
	 */
	vTaskDelay(
		pdMS_TO_TICKS(
			TASK_TEST_CPU_IDLE_REFERENCE_MS));

	tick_end = xTaskGetTickCount();
	idle_end = g_task_idle_cnt;

	task_test_cpu_idle_reference_count =
		(uint32_t)(idle_end - idle_start);

	task_test_cpu_idle_reference_ms =
		task_test_ticks_to_ms(
			(TickType_t)(tick_end - tick_start));

	return
		((0ul != task_test_cpu_idle_reference_count) &&
		 (0ul != task_test_cpu_idle_reference_ms));
}

static bool task_test_cpu_take_snapshot(
	task_test_cpu_snapshot_t *p_snapshot)
{
	/* Declare & Initialize Function variables */
	bool idle_found;
	bool test_found;
	bool display_found;
	bool eeprom_found;
	bool gatekeeper_found;

	UBaseType_t index;
	UBaseType_t task_count;
	uint32_t total_runtime;

	if (NULL == p_snapshot)
	{
		return false;
	}

	(void)memset(p_snapshot, 0, sizeof(*p_snapshot));

	idle_found = false;
	test_found = false;
	display_found = false;
	eeprom_found = false;
	gatekeeper_found = false;
	total_runtime = 0ul;

	/*
	 * The array is static so this diagnostic code does not consume
	 * Task Test stack.
	 */
	task_count = uxTaskGetSystemState(
		task_test_cpu_task_status,
		TASK_TEST_CPU_MAX_TASKS,
		&total_runtime);

	if (0u == task_count)
	{
		return false;
	}

	p_snapshot->total_runtime = total_runtime;

	for (index = 0u; index < task_count; index++)
	{
		p_snapshot->tasks_runtime_sum +=
			task_test_cpu_task_status[index].ulRunTimeCounter;

		if (task_test_cpu_task_status[index].xHandle ==
			h_task_test)
		{
			p_snapshot->test_runtime =
				task_test_cpu_task_status[index].ulRunTimeCounter;

			test_found = true;
		}
		else if (task_test_cpu_task_status[index].xHandle ==
				 h_task_display)
		{
			p_snapshot->display_runtime =
				task_test_cpu_task_status[index].ulRunTimeCounter;

			display_found = true;
		}
		else if (task_test_cpu_task_status[index].xHandle ==
				 h_task_eeprom)
		{
			p_snapshot->eeprom_runtime =
				task_test_cpu_task_status[index].ulRunTimeCounter;

			eeprom_found = true;
		}
		else if (task_test_cpu_task_status[index].xHandle ==
				 h_task_i2c_gatekeeper)
		{
			p_snapshot->gatekeeper_runtime =
				task_test_cpu_task_status[index].ulRunTimeCounter;

			gatekeeper_found = true;
		}
		else if (
			(NULL != task_test_cpu_task_status[index].pcTaskName) &&
			(0 == strcmp(
				task_test_cpu_task_status[index].pcTaskName,
				"IDLE")))
		{
			p_snapshot->idle_runtime =
				task_test_cpu_task_status[index].ulRunTimeCounter;

			idle_found = true;
		}
		else
		{
			/* No action required for other tasks. */
		}
	}

	return (
		(0ul != p_snapshot->total_runtime) &&
		idle_found &&
		test_found &&
		display_found &&
		eeprom_found &&
		gatekeeper_found);
}

static void task_test_cpu_run(
	uint32_t transactions,
	uint16_t payload_length,
	task_test_cpu_report_t *p_report)
{
	bool snapshot_start_ok;
	bool snapshot_end_ok;
	bool setup_ok;
	uint8_t expected_value;

	uint32_t index;
	uint32_t idle_hook_start;
	uint32_t idle_hook_end;

	uint64_t numerator;
	uint64_t denominator;

	TickType_t tick_start;
	TickType_t tick_end;

	i2c_driver_status_t status;

	task_test_cpu_snapshot_t snapshot_start;
	task_test_cpu_snapshot_t snapshot_end;

	if (NULL == p_report)
	{
		return;
	}

	(void)memset(p_report, 0, sizeof(*p_report));

	p_report->transactions_requested = transactions;
	p_report->payload_length = payload_length;

	if ((0ul == transactions) ||
		(0u == payload_length) ||
		(payload_length > TASK_TEST_CPU_BLOCK_LENGTH))
	{
		return;
	}

	/* Prepare the PCF8574 outside the timed RX interval. */
	setup_ok = task_test_prepare_pcf8574_read(&expected_value);

	if (false == setup_ok)
	{
		return;
	}

	(void)memset(task_test_cpu_payload,
				 0,
				 payload_length);

	snapshot_start_ok =
		task_test_cpu_take_snapshot(&snapshot_start);

	idle_hook_start = g_task_idle_cnt;
	tick_start = xTaskGetTickCount();

	/*
	 * No logging or data-comparison work is performed inside this loop.
	 * Every transaction is a real known-length I2C reception.
	 */
	for (index = 0ul; index < transactions; index++)
	{
		status = i2c_driver_receive(
			TASK_TEST_CPU_DEVICE_ADDRESS,
			task_test_cpu_payload,
			payload_length,
			TASK_TEST_CPU_TRANSFER_TIMEOUT,
			TASK_TEST_CPU_QUEUE_WAIT);

		if (I2C_DRIVER_STATUS_OK == status)
		{
			p_report->transactions_successful++;
		}
		else
		{
			p_report->transactions_errors++;
		}
	}

	tick_end = xTaskGetTickCount();
	idle_hook_end = g_task_idle_cnt;

	snapshot_end_ok =
		task_test_cpu_take_snapshot(&snapshot_end);

	if ((false == snapshot_start_ok) ||
		(false == snapshot_end_ok))
	{
		return;
	}

	p_report->data_valid =
		task_test_buffer_is_value(
			task_test_cpu_payload,
			payload_length,
			expected_value);

	p_report->elapsed_ms =
		task_test_ticks_to_ms(
			(TickType_t)(tick_end - tick_start));

	p_report->total_runtime =
		(uint32_t)(
			snapshot_end.total_runtime -
			snapshot_start.total_runtime);

	p_report->tasks_runtime_sum =
		(uint32_t)(
			snapshot_end.tasks_runtime_sum -
			snapshot_start.tasks_runtime_sum);

	p_report->idle_runtime =
		(uint32_t)(
			snapshot_end.idle_runtime -
			snapshot_start.idle_runtime);

	p_report->test_runtime =
		(uint32_t)(
			snapshot_end.test_runtime -
			snapshot_start.test_runtime);

	p_report->display_runtime =
		(uint32_t)(
			snapshot_end.display_runtime -
			snapshot_start.display_runtime);

	p_report->eeprom_runtime =
		(uint32_t)(
			snapshot_end.eeprom_runtime -
			snapshot_start.eeprom_runtime);

	p_report->gatekeeper_runtime =
		(uint32_t)(
			snapshot_end.gatekeeper_runtime -
			snapshot_start.gatekeeper_runtime);

	p_report->cpu_idle_x100 =
		task_test_cpu_percent_x100(
			p_report->idle_runtime,
			p_report->tasks_runtime_sum);

	if (p_report->cpu_idle_x100 <=
		TASK_TEST_CPU_PERCENT_SCALE)
	{
		p_report->cpu_busy_x100 =
			TASK_TEST_CPU_PERCENT_SCALE -
			p_report->cpu_idle_x100;
	}

	p_report->idle_hook_count =
		(uint32_t)(idle_hook_end - idle_hook_start);

	p_report->idle_hook_valid =
		((0ul != task_test_cpu_idle_reference_count) &&
		 (0ul != task_test_cpu_idle_reference_ms) &&
		 (0ul != p_report->elapsed_ms));

	if (true == p_report->idle_hook_valid)
	{
		numerator =
			(uint64_t)p_report->idle_hook_count *
			(uint64_t)task_test_cpu_idle_reference_ms *
			(uint64_t)TASK_TEST_CPU_PERCENT_SCALE;

		denominator =
			(uint64_t)task_test_cpu_idle_reference_count *
			(uint64_t)p_report->elapsed_ms;

		p_report->cpu_idle_hook_x100 =
			(uint32_t)(
				(numerator + (denominator / 2ull)) /
				denominator);

		if (p_report->cpu_idle_hook_x100 >
			TASK_TEST_CPU_PERCENT_SCALE)
		{
			p_report->cpu_idle_hook_x100 =
				TASK_TEST_CPU_PERCENT_SCALE;
		}

		p_report->cpu_busy_hook_x100 =
			TASK_TEST_CPU_PERCENT_SCALE -
			p_report->cpu_idle_hook_x100;
	}

	if (0ul != p_report->elapsed_ms)
	{
		p_report->throughput_x100 =
			(uint32_t)(
				(
					((uint64_t)
					 p_report->transactions_successful *
					 100000ull) +
					((uint64_t)
					 p_report->elapsed_ms / 2ull)
				) /
				(uint64_t)p_report->elapsed_ms);
	}

	p_report->valid =
		(
			(0ul != p_report->total_runtime) &&
			(0ul != p_report->tasks_runtime_sum) &&
			(true == p_report->idle_hook_valid) &&
			(true == p_report->data_valid) &&
			(transactions ==
			 p_report->transactions_successful) &&
			(0ul ==
			 p_report->transactions_errors)
		);
}

static void task_test_cpu_print_report(
	const char *p_title,
	const task_test_cpu_report_t *p_report)
{
	/* Declare & Initialize Function variables */
	uint32_t test_x100;
	uint32_t display_x100;
	uint32_t eeprom_x100;
	uint32_t gatekeeper_x100;

	if ((NULL == p_title) ||
		(NULL == p_report))
	{
		return;
	}

	test_x100 =
		task_test_cpu_percent_x100(
			p_report->test_runtime,
			p_report->tasks_runtime_sum);

	display_x100 =
		task_test_cpu_percent_x100(
			p_report->display_runtime,
			p_report->tasks_runtime_sum);

	eeprom_x100 =
		task_test_cpu_percent_x100(
			p_report->eeprom_runtime,
			p_report->tasks_runtime_sum);

	gatekeeper_x100 =
		task_test_cpu_percent_x100(
			p_report->gatekeeper_runtime,
			p_report->tasks_runtime_sum);

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" CPU BENCHMARK - %s", p_title);
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);

	LOGGER_INFO(
		" Transactions requested ......... %lu",
		(unsigned long)
		p_report->transactions_requested);

	LOGGER_INFO(
		" Transactions successful ........ %lu",
		(unsigned long)
		p_report->transactions_successful);

	LOGGER_INFO(
		" Transactions errors ............ %lu",
		(unsigned long)
		p_report->transactions_errors);

	LOGGER_INFO(
		" Payload length ................. %lu bytes",
		(unsigned long)
		p_report->payload_length);

	LOGGER_INFO(
		" Benchmark time ................. %lu ms",
		(unsigned long)
		p_report->elapsed_ms);

	LOGGER_INFO(
		" Throughput ..................... %lu.%02lu rx/s",
		(unsigned long)
		(p_report->throughput_x100 / 100ul),
		(unsigned long)
		(p_report->throughput_x100 % 100ul));

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" CPU busy - runtime stats ....... %lu.%02lu %%",
		(unsigned long)
		(p_report->cpu_busy_x100 / 100ul),
		(unsigned long)
		(p_report->cpu_busy_x100 % 100ul));

	LOGGER_INFO(
		" CPU idle - runtime stats ....... %lu.%02lu %%",
		(unsigned long)
		(p_report->cpu_idle_x100 / 100ul),
		(unsigned long)
		(p_report->cpu_idle_x100 % 100ul));

	LOGGER_INFO(
		" CPU busy - Idle Hook ........... %lu.%02lu %%",
		(unsigned long)
		(p_report->cpu_busy_hook_x100 / 100ul),
		(unsigned long)
		(p_report->cpu_busy_hook_x100 % 100ul));

	LOGGER_INFO(
		" CPU spare - Idle Hook .......... %lu.%02lu %%",
		(unsigned long)
		(p_report->cpu_idle_hook_x100 / 100ul),
		(unsigned long)
		(p_report->cpu_idle_hook_x100 % 100ul));

	LOGGER_INFO(
		" Idle Hook calibration .......... %s",
		task_test_result_text(p_report->idle_hook_valid));

	LOGGER_INFO(
		" RX data valid .................. %s",
		task_test_result_text(p_report->data_valid));

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Task Test runtime .............. %lu.%02lu %%",
		(unsigned long)(test_x100 / 100ul),
		(unsigned long)(test_x100 % 100ul));

	LOGGER_INFO(
		" Task Display runtime ........... %lu.%02lu %%",
		(unsigned long)(display_x100 / 100ul),
		(unsigned long)(display_x100 % 100ul));

	LOGGER_INFO(
		" Task EEPROM runtime ............ %lu.%02lu %%",
		(unsigned long)(eeprom_x100 / 100ul),
		(unsigned long)(eeprom_x100 % 100ul));

	LOGGER_INFO(
		" I2C Gatekeeper runtime ......... %lu.%02lu %%",
		(unsigned long)(gatekeeper_x100 / 100ul),
		(unsigned long)(gatekeeper_x100 % 100ul));

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Benchmark result ............... %s",
		task_test_result_text(p_report->valid));

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
}

static void task_test_burst_run(
	task_test_burst_report_t *p_report)
{
	uint32_t index;
	uint32_t start_cycles;
	uint32_t end_cycles;
	uint32_t gatekeeper_rx_start;
	uint32_t rx_dma_start;

	bool setup_ok;
	uint8_t expected_value;
	i2c_driver_status_t status;

	if (NULL == p_report)
	{
		return;
	}

	(void)memset(p_report, 0, sizeof(*p_report));
	(void)memset(task_test_burst_payload,
				 0,
				 sizeof(task_test_burst_payload));

	p_report->transactions_requested =
		TASK_TEST_BURST_TRANSACTIONS;

	p_report->payload_length =
		TASK_TEST_BURST_LENGTH;

	setup_ok = task_test_prepare_pcf8574_read(&expected_value);

	if (false == setup_ok)
	{
		return;
	}

	gatekeeper_rx_start =
		g_task_i2c_gatekeeper_rx_cnt;

	rx_dma_start =
		g_task_i2c_gatekeeper_rx_dma_cplt_cnt;

	cycle_counter_init();
	start_cycles = cycle_counter_get();

	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		status = i2c_driver_receive(
			TASK_TEST_CPU_DEVICE_ADDRESS,
			task_test_burst_payload[index],
			TASK_TEST_BURST_LENGTH,
			TASK_TEST_CPU_TRANSFER_TIMEOUT,
			TASK_TEST_CPU_QUEUE_WAIT);

		if (I2C_DRIVER_STATUS_OK == status)
		{
			p_report->transactions_successful++;
		}
		else
		{
			p_report->transactions_errors++;
		}
	}

	end_cycles = cycle_counter_get();

	p_report->producer_submit_us =
		task_test_cycles_to_us(
			(uint32_t)(end_cycles - start_cycles));

	p_report->total_completion_us =
		p_report->producer_submit_us;

	p_report->gatekeeper_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_cnt -
			gatekeeper_rx_start);

	p_report->rx_dma_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_dma_cplt_cnt -
			rx_dma_start);

	p_report->producer_released_early =
		(p_report->producer_submit_us <
		 p_report->total_completion_us);

	p_report->data_valid = true;

	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		if (false == task_test_buffer_is_value(
			task_test_burst_payload[index],
			TASK_TEST_BURST_LENGTH,
			expected_value))
		{
			p_report->data_valid = false;
			break;
		}
	}

	p_report->valid =
		(
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->transactions_successful) &&
			(0ul ==
			 p_report->transactions_errors) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->gatekeeper_completed) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->rx_dma_completed) &&
			(true ==
			 p_report->data_valid)
		);
}

static void task_test_burst_print_report(
	const task_test_burst_report_t *p_report)
{
	if (NULL == p_report)
	{
		return;
	}

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" BURST TEST - 4 x 32 BYTES");
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);

	LOGGER_INFO(
		" Transactions requested ......... %lu",
		(unsigned long)
		p_report->transactions_requested);

	LOGGER_INFO(
		" Transactions successful ........ %lu",
		(unsigned long)
		p_report->transactions_successful);

	LOGGER_INFO(
		" Transactions errors ............ %lu",
		(unsigned long)
		p_report->transactions_errors);

	LOGGER_INFO(
		" Gatekeeper completed ........... %lu / %lu",
		(unsigned long)
		p_report->gatekeeper_completed,
		(unsigned long)
		TASK_TEST_BURST_TRANSACTIONS);

	LOGGER_INFO(
		" RX DMA callbacks ............... %lu / %lu",
		(unsigned long)
		p_report->rx_dma_completed,
		(unsigned long)
		TASK_TEST_BURST_TRANSACTIONS);

	LOGGER_INFO(
		" Payload length ................. %lu bytes",
		(unsigned long)
		p_report->payload_length);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Producer submit time ........... %lu us",
		(unsigned long)
		p_report->producer_submit_us);

	LOGGER_INFO(
		" Total completion time .......... %lu us",
		(unsigned long)
		p_report->total_completion_us);

	LOGGER_INFO(
		" Producer released before end ... %s",
		(true == p_report->producer_released_early) ?
		"YES" : "NO");

	LOGGER_INFO(
		" RX data valid .................. %s",
		task_test_result_text(
			p_report->data_valid));

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Burst result ................... %s",
		task_test_result_text(
			p_report->valid));

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
}

static uint32_t task_test_cycles_to_us(
	uint32_t cycles)
{
	if (0ul == SystemCoreClock)
	{
		return 0ul;
	}

	return (uint32_t)(
		((uint64_t)cycles * 1000000ull) /
		(uint64_t)SystemCoreClock);
}

static uint32_t task_test_cpu_percent_x100(
	uint32_t part,
	uint32_t total)
{
	/* Declare & Initialize Function variables */
	uint32_t result;

	if (0ul == total)
	{
		return 0ul;
	}

	result =
		(uint32_t)(
			(
				((uint64_t)part *
				 TASK_TEST_CPU_PERCENT_SCALE) +
				((uint64_t)total / 2ull)
			) /
			(uint64_t)total);

	if (result > TASK_TEST_CPU_PERCENT_SCALE)
	{
		result = TASK_TEST_CPU_PERCENT_SCALE;
	}

	return result;
}

static const char *task_test_result_text(bool result)
{
	return (true == result) ? "PASS" : "FAIL";
}

static uint32_t task_test_ticks_to_ms(TickType_t ticks)
{
	return (uint32_t)(((uint64_t)ticks * 1000ull) /
					  (uint64_t)configTICK_RATE_HZ);
}

/********************** end of file ******************************************/
