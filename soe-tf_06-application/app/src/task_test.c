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
#include "i2c_driver.h"
#include "task_i2c_gatekeeper.h"

/********************** macros and definitions *******************************/
#define G_TASK_TEST_CNT_INI				0ul

#define TASK_TEST_DEL_START				(pdMS_TO_TICKS(1000ul))
#define TASK_TEST_QUEUE_WAIT			(pdMS_TO_TICKS(100ul))
#define TASK_TEST_COMPLETION_WAIT		(pdMS_TO_TICKS(5000ul))

#define TASK_TEST_EEPROM_ADDRESS		0x0000u
#define TASK_TEST_EEPROM_PATTERN_BASE	0xA0u

#define TASK_TEST_DISPLAY_CMD_EXPECTED	5ul
#define TASK_TEST_EEPROM_CMD_EXPECTED	1ul
#define TASK_TEST_I2C_TX_EXPECTED		365ul

#define TASK_TEST_DISPLAY_LINE_1		"    ACTIVIDAD 06    "
#define TASK_TEST_DISPLAY_LINE_2		" DEVICE DRIVER - TX "
#define TASK_TEST_DISPLAY_LINE_3		"  MEMORY POOL+DMA   "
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

#define TASK_TEST_ASYNC_BURSTS                   100ul
#define TASK_TEST_ASYNC_BLOCKS_PER_BURST         I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT
#define TASK_TEST_ASYNC_PAYLOAD_LENGTH           I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE
#define TASK_TEST_ASYNC_WAIT                     (pdMS_TO_TICKS(5000ul))

#define TASK_TEST_BURST_TRANSACTIONS             I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT
#define TASK_TEST_BURST_LENGTH                   I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE
#define TASK_TEST_BURST_WAIT                     (pdMS_TO_TICKS(5000ul))


/********************** internal data declaration ****************************/
typedef struct
{
	uint32_t completion_bits;
	uint32_t elapsed_ms;

	UBaseType_t queue_display_pending;
	UBaseType_t queue_eeprom_pending;
	UBaseType_t queue_i2c_pending;
	UBaseType_t pool_buffers_free;

	size_t heap_free_now;
	size_t heap_minimum_ever_free;

	UBaseType_t stack_test_free;
	UBaseType_t stack_display_free;
	UBaseType_t stack_eeprom_free;
	UBaseType_t stack_gatekeeper_free;

	bool completion_ok;
	bool display_ok;
	bool eeprom_ok;
	bool i2c_ok;
	bool dma_callbacks_ok;
	bool memory_pool_ok;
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
	bool valid;
} task_test_cpu_report_t;

typedef struct
{
	uint32_t bursts_requested;
	uint32_t requests_expected;
	uint32_t buffers_acquired;
	uint32_t requests_submitted;
	uint32_t requests_completed;

	uint32_t dma_transfer_starts;
	uint32_t dma_tx_complete_callbacks;
	uint32_t dma_error_callbacks;
	uint32_t transfer_timeouts;
	uint32_t dma_config_errors;

	uint32_t pool_take_operations;
	uint32_t pool_release_operations;
	uint32_t pool_errors;
	uint32_t wait_idle_failures;

	UBaseType_t queue_peak_pending;
	UBaseType_t pool_buffers_free;
	uint32_t pool_peak_blocks_used;

	bool valid;
} task_test_async_pool_report_t;

typedef struct
{
	uint32_t transactions_requested;
	uint32_t transactions_submitted;
	uint32_t transactions_completed;
	uint32_t transactions_errors;

	uint32_t dma_transfer_starts;
	uint32_t dma_tx_complete_callbacks;
	uint32_t dma_error_callbacks;
	uint32_t transfer_timeouts;
	uint32_t dma_config_errors;

	uint16_t payload_length;

	uint32_t producer_submit_us;
	uint32_t total_completion_us;

	UBaseType_t pool_buffers_free;

	bool wait_idle_ok;
	bool producer_released_early;
	bool valid;
} task_test_burst_report_t;


/********************** internal functions declaration ***********************/
static void task_test_send_display_commands(void);
static void task_test_send_eeprom_command(void);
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

static void task_test_async_pool_run(
	task_test_async_pool_report_t *p_report);

static void task_test_async_pool_print_report(
	const task_test_async_pool_report_t *p_report);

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

static task_test_cpu_report_t
	task_test_cpu_short_report;

static task_test_cpu_report_t
	task_test_cpu_block_report;

static task_test_async_pool_report_t
	task_test_async_pool_report;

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

	/* Wait until both device tasks complete their complete command sequences. */
	completion_received = task_test_wait_for_completion(&completion_bits);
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
								 task_test_report.i2c_ok &&
								 task_test_report.dma_callbacks_ok &&
								 task_test_report.memory_pool_ok &&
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
	 * Validate that all four pool blocks can be owned and queued
	 * simultaneously through the asynchronous API.
	 */
	task_test_async_pool_run(
		&task_test_async_pool_report);

	task_test_async_pool_print_report(
		&task_test_async_pool_report);

	/*
	 * Measure the real producer submit time without suspending the scheduler,
	 * and compare it with the time required to complete the fourth DMA transfer.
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

	/* Prepare one complete EEPROM page test pattern. */
	command.id = TASK_EEPROM_CMD_SELF_TEST;
	command.memory_address = TASK_TEST_EEPROM_ADDRESS;
	command.length = TASK_EEPROM_TEST_DATA_LENGTH;

	for (index = 0ul; index < TASK_EEPROM_TEST_DATA_LENGTH; index++)
	{
		command.data[index] = (uint8_t)(TASK_TEST_EEPROM_PATTERN_BASE + index);
	}

	/* Send EEPROM self-test command. */
	result = xQueueSendToBack(h_queue_eeprom, &command, TASK_TEST_QUEUE_WAIT);
	configASSERT(pdPASS == result);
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

	/* Validate the exact number of Activity 06 DMA transmissions. */
	task_test_report.dma_callbacks_ok =
		((TASK_TEST_I2C_TX_EXPECTED == g_task_i2c_gatekeeper_dma_start_cnt) &&
		 (TASK_TEST_I2C_TX_EXPECTED == g_task_i2c_gatekeeper_dma_tx_cplt_isr_cnt) &&
		 (0ul == g_task_i2c_gatekeeper_dma_error_isr_cnt) &&
		 (0ul == g_task_i2c_gatekeeper_timeout_cnt) &&
		 (0ul == g_task_i2c_gatekeeper_dma_config_error_cnt));

	task_test_report.i2c_ok =
		((TASK_TEST_I2C_TX_EXPECTED == g_task_i2c_gatekeeper_cnt) &&
		 (TASK_TEST_I2C_TX_EXPECTED == g_task_i2c_gatekeeper_ok_cnt) &&
		 (0ul == g_task_i2c_gatekeeper_error_cnt) &&
		 (true == task_test_report.dma_callbacks_ok));

	/* Read pending requests and available memory-pool blocks. */
	task_test_report.queue_display_pending = uxQueueMessagesWaiting(h_queue_display);
	task_test_report.queue_eeprom_pending = uxQueueMessagesWaiting(h_queue_eeprom);
	task_test_report.queue_i2c_pending = uxQueueMessagesWaiting(h_queue_i2c_driver);
	task_test_report.pool_buffers_free = uxQueueMessagesWaiting(h_queue_i2c_memory_pool);

	/* Validate memory-pool ownership accounting and final restoration. */
	task_test_report.memory_pool_ok =
		((TASK_TEST_I2C_TX_EXPECTED == g_i2c_driver_pool_take_cnt) &&
		 (TASK_TEST_I2C_TX_EXPECTED == g_i2c_driver_pool_release_cnt) &&
		 (0ul == g_i2c_driver_pool_error_cnt) &&
		 (I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT == task_test_report.pool_buffers_free) &&
		 (0ul < g_i2c_driver_pool_peak_used) &&
		 (I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT >= g_i2c_driver_pool_peak_used));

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
	/* Print the common activity identification. */
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" DEVICE DRIVER TEST REPORT");
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" Activity ....................... 06");
	LOGGER_INFO(" Operation ...................... TRANSMISSION");
	LOGGER_INFO(" Transfer mode .................. DMA");
	LOGGER_INFO(" Memory pool .................... YES");
	LOGGER_INFO(" Synchronization ................ GATEKEEPER TASK");
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	/* Print functional test results. */
	LOGGER_INFO(" Completion notification ........ %s",
				task_test_result_text(task_test_report.completion_ok));
	LOGGER_INFO(" LCD command sequence ........... %s",
				task_test_result_text(task_test_report.display_ok));
	LOGGER_INFO(" EEPROM page-write ACK .......... %s",
				task_test_result_text(task_test_report.eeprom_ok));
	LOGGER_INFO(" I2C DMA transmissions .......... %s",
				task_test_result_text(task_test_report.i2c_ok));
	LOGGER_INFO(" LCD visual verification ........ MANUAL");
	LOGGER_INFO(" EEPROM readback ................ ACTIVITY 07");
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	/* Print device-task counters. */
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

	/* Print gatekeeper counters. */
	LOGGER_INFO(" I2C transactions ............... %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_cnt,
				(unsigned long)TASK_TEST_I2C_TX_EXPECTED);
	LOGGER_INFO(" I2C successful ................. %lu",
				(unsigned long)g_task_i2c_gatekeeper_ok_cnt);
	LOGGER_INFO(" I2C errors ..................... %lu",
				(unsigned long)g_task_i2c_gatekeeper_error_cnt);
	LOGGER_INFO(" DMA transfer starts ............ %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_dma_start_cnt,
				(unsigned long)TASK_TEST_I2C_TX_EXPECTED);
	LOGGER_INFO(" DMA TX complete callbacks ...... %lu / %lu",
				(unsigned long)g_task_i2c_gatekeeper_dma_tx_cplt_isr_cnt,
				(unsigned long)TASK_TEST_I2C_TX_EXPECTED);
	LOGGER_INFO(" DMA/I2C error callbacks ........ %lu",
				(unsigned long)g_task_i2c_gatekeeper_dma_error_isr_cnt);
	LOGGER_INFO(" DMA transfer timeouts .......... %lu",
				(unsigned long)g_task_i2c_gatekeeper_timeout_cnt);
	LOGGER_INFO(" DMA configuration errors ....... %lu",
				(unsigned long)g_task_i2c_gatekeeper_dma_config_error_cnt);
	LOGGER_INFO(" DMA callbacks valid ............ %s",
				task_test_result_text(task_test_report.dma_callbacks_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	/* Print memory-pool ownership and usage counters. */
	LOGGER_INFO(" Pool blocks .................... %lu x %lu bytes",
				(unsigned long)I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT,
				(unsigned long)I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE);
	LOGGER_INFO(" Pool take operations ........... %lu / %lu",
				(unsigned long)g_i2c_driver_pool_take_cnt,
				(unsigned long)TASK_TEST_I2C_TX_EXPECTED);
	LOGGER_INFO(" Pool release operations ........ %lu / %lu",
				(unsigned long)g_i2c_driver_pool_release_cnt,
				(unsigned long)TASK_TEST_I2C_TX_EXPECTED);
	LOGGER_INFO(" Pool errors .................... %lu",
				(unsigned long)g_i2c_driver_pool_error_cnt);
	LOGGER_INFO(" Pool peak blocks used .......... %lu / %lu",
				(unsigned long)g_i2c_driver_pool_peak_used,
				(unsigned long)I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);
	LOGGER_INFO(" Pool buffers free .............. %lu / %lu",
				(unsigned long)task_test_report.pool_buffers_free,
				(unsigned long)I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);
	LOGGER_INFO(" Memory pool restored ........... %s",
				task_test_result_text(task_test_report.memory_pool_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	/* Print final request-queue occupancy. */
	LOGGER_INFO(" Display queue pending .......... %lu",
				(unsigned long)task_test_report.queue_display_pending);
	LOGGER_INFO(" EEPROM queue pending ........... %lu",
				(unsigned long)task_test_report.queue_eeprom_pending);
	LOGGER_INFO(" I2C queue pending .............. %lu",
				(unsigned long)task_test_report.queue_i2c_pending);
	LOGGER_INFO(" Request queues empty ........... %s",
				task_test_result_text(task_test_report.queues_ok));
	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	/* Print dynamic-memory measurements. */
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

	/* Print stack high-water marks already available before this report. */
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
	/* Declare & Initialize Function variables */
	bool snapshot_start_ok;
	bool snapshot_end_ok;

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

	/*
	 * Keep BL high and EN, RS and RW low.
	 * The LCD does not latch data while EN remains low.
	 */
	(void)memset(
		task_test_cpu_payload,
		TASK_TEST_CPU_IDLE_OUTPUT,
		payload_length);

	/* Capture the initial scheduler state. */
	snapshot_start_ok =
		task_test_cpu_take_snapshot(&snapshot_start);

	idle_hook_start = g_task_idle_cnt;
	tick_start = xTaskGetTickCount();

	/*
	 * No logging is allowed inside this loop.
	 * Every transaction uses the real I2C driver and gatekeeper.
	 */
	for (index = 0ul; index < transactions; index++)
	{
		status = i2c_driver_transmit(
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

	/* Capture the final scheduler state. */
	snapshot_end_ok =
		task_test_cpu_take_snapshot(&snapshot_end);

	if ((false == snapshot_start_ok) ||
		(false == snapshot_end_ok))
	{
		return;
	}

	/*
	 * Unsigned subtraction remains valid if a 32-bit counter
	 * wraps once during the measurement.
	 */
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

	/*
	 * throughput_x100:
	 *
	 * tx/s × 100 =
	 * transactions × 1000 ms/s × 100 / elapsed_ms
	 */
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
		" Throughput ..................... %lu.%02lu tx/s",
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

static void task_test_async_pool_run(
	task_test_async_pool_report_t *p_report)
{
	/* Declare & Initialize Function variables */
	bool burst_valid;
	uint32_t burst;
	uint32_t index;

	uint32_t gatekeeper_start;
	uint32_t dma_start_start;
	uint32_t dma_tx_complete_start;
	uint32_t dma_error_start;
	uint32_t timeout_start;
	uint32_t dma_config_error_start;

	uint32_t take_start;
	uint32_t release_start;
	uint32_t pool_error_start;

	UBaseType_t queue_pending;

	uint8_t *p_buffers[TASK_TEST_ASYNC_BLOCKS_PER_BURST];

	i2c_driver_status_t status;

	if (NULL == p_report)
	{
		return;
	}

	(void)memset(p_report, 0, sizeof(*p_report));

	p_report->bursts_requested =
		TASK_TEST_ASYNC_BURSTS;

	p_report->requests_expected =
		TASK_TEST_ASYNC_BURSTS *
		TASK_TEST_ASYNC_BLOCKS_PER_BURST;

	gatekeeper_start =
		g_task_i2c_gatekeeper_cnt;

	dma_start_start =
		g_task_i2c_gatekeeper_dma_start_cnt;

	dma_tx_complete_start =
		g_task_i2c_gatekeeper_dma_tx_cplt_isr_cnt;

	dma_error_start =
		g_task_i2c_gatekeeper_dma_error_isr_cnt;

	timeout_start =
		g_task_i2c_gatekeeper_timeout_cnt;

	dma_config_error_start =
		g_task_i2c_gatekeeper_dma_config_error_cnt;

	take_start =
		g_i2c_driver_pool_take_cnt;

	release_start =
		g_i2c_driver_pool_release_cnt;

	pool_error_start =
		g_i2c_driver_pool_error_cnt;

	for (burst = 0ul;
		 burst < TASK_TEST_ASYNC_BURSTS;
		 burst++)
	{
		burst_valid = true;
		(void)memset(p_buffers, 0, sizeof(p_buffers));

		/* Acquire all pool blocks before submitting any request. */
		for (index = 0ul;
			 index < TASK_TEST_ASYNC_BLOCKS_PER_BURST;
			 index++)
		{
			status = i2c_driver_memory_pool_acquire(
				&p_buffers[index],
				TASK_TEST_CPU_QUEUE_WAIT);

			if (I2C_DRIVER_STATUS_OK != status)
			{
				burst_valid = false;
				break;
			}

			p_report->buffers_acquired++;

			/*
			 * Keep BL high and EN, RS and RW low.
			 * Repeated 0x08 values do not latch LCD data.
			 */
			(void)memset(
				p_buffers[index],
				TASK_TEST_CPU_IDLE_OUTPUT,
				TASK_TEST_ASYNC_PAYLOAD_LENGTH);
		}

		if (false == burst_valid)
		{
			for (index = 0ul;
				 index < TASK_TEST_ASYNC_BLOCKS_PER_BURST;
				 index++)
			{
				if (NULL != p_buffers[index])
				{
					(void)i2c_driver_memory_pool_release(
						p_buffers[index]);

					p_buffers[index] = NULL;
				}
			}

			break;
		}

		/*
		 * Suspend scheduling only while enqueuing this four-request burst.
		 * All queue operations use zero wait time, so no blocking call is
		 * made while the scheduler is suspended.
		 */
		vTaskSuspendAll();

		for (index = 0ul;
			 index < TASK_TEST_ASYNC_BLOCKS_PER_BURST;
			 index++)
		{
			status = i2c_driver_transmit_async(
				TASK_TEST_CPU_DEVICE_ADDRESS,
				p_buffers[index],
				TASK_TEST_ASYNC_PAYLOAD_LENGTH,
				TASK_TEST_CPU_TRANSFER_TIMEOUT,
				0u);

			if (I2C_DRIVER_STATUS_OK == status)
			{
				p_report->requests_submitted++;
				p_buffers[index] = NULL;
			}
			else
			{
				burst_valid = false;
			}
		}

		queue_pending =
			uxQueueMessagesWaiting(
				h_queue_i2c_driver);

		if (queue_pending >
			p_report->queue_peak_pending)
		{
			p_report->queue_peak_pending =
				queue_pending;
		}

		(void)xTaskResumeAll();

		/* Return any block whose request could not be queued. */
		for (index = 0ul;
			 index < TASK_TEST_ASYNC_BLOCKS_PER_BURST;
			 index++)
		{
			if (NULL != p_buffers[index])
			{
				(void)i2c_driver_memory_pool_release(
					p_buffers[index]);

				p_buffers[index] = NULL;
			}
		}

		status = i2c_driver_wait_idle(
			TASK_TEST_ASYNC_WAIT);

		if (I2C_DRIVER_STATUS_OK != status)
		{
			p_report->wait_idle_failures++;
			break;
		}

		if (false == burst_valid)
		{
			break;
		}
	}

	status = i2c_driver_wait_idle(
		TASK_TEST_ASYNC_WAIT);

	if (I2C_DRIVER_STATUS_OK != status)
	{
		p_report->wait_idle_failures++;
	}

	p_report->requests_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_cnt -
			gatekeeper_start);

	p_report->dma_transfer_starts =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_start_cnt -
			dma_start_start);

	p_report->dma_tx_complete_callbacks =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_tx_cplt_isr_cnt -
			dma_tx_complete_start);

	p_report->dma_error_callbacks =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_error_isr_cnt -
			dma_error_start);

	p_report->transfer_timeouts =
		(uint32_t)(
			g_task_i2c_gatekeeper_timeout_cnt -
			timeout_start);

	p_report->dma_config_errors =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_config_error_cnt -
			dma_config_error_start);

	p_report->pool_take_operations =
		(uint32_t)(
			g_i2c_driver_pool_take_cnt -
			take_start);

	p_report->pool_release_operations =
		(uint32_t)(
			g_i2c_driver_pool_release_cnt -
			release_start);

	p_report->pool_errors =
		(uint32_t)(
			g_i2c_driver_pool_error_cnt -
			pool_error_start);

	p_report->pool_peak_blocks_used =
		g_i2c_driver_pool_peak_used;

	p_report->pool_buffers_free =
		uxQueueMessagesWaiting(
			h_queue_i2c_memory_pool);

	p_report->valid =
		(
			(p_report->requests_expected ==
			 p_report->buffers_acquired) &&
			(p_report->requests_expected ==
			 p_report->requests_submitted) &&
			(p_report->requests_expected ==
			 p_report->requests_completed) &&
			(p_report->requests_expected ==
			 p_report->dma_transfer_starts) &&
			(p_report->requests_expected ==
			 p_report->dma_tx_complete_callbacks) &&
			(0ul ==
			 p_report->dma_error_callbacks) &&
			(0ul ==
			 p_report->transfer_timeouts) &&
			(0ul ==
			 p_report->dma_config_errors) &&
			(p_report->requests_expected ==
			 p_report->pool_take_operations) &&
			(p_report->requests_expected ==
			 p_report->pool_release_operations) &&
			(0ul ==
			 p_report->pool_errors) &&
			(0ul ==
			 p_report->wait_idle_failures) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT ==
			 p_report->queue_peak_pending) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT ==
			 p_report->pool_peak_blocks_used) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT ==
			 p_report->pool_buffers_free)
		);
}

static void task_test_async_pool_print_report(
	const task_test_async_pool_report_t *p_report)
{
	if (NULL == p_report)
	{
		return;
	}

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" ASYNC MEMORY POOL TEST");
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);

	LOGGER_INFO(
		" Bursts requested ............... %lu",
		(unsigned long)
		p_report->bursts_requested);

	LOGGER_INFO(
		" Blocks per burst ............... %lu",
		(unsigned long)
		TASK_TEST_ASYNC_BLOCKS_PER_BURST);

	LOGGER_INFO(
		" Payload length ................. %lu bytes",
		(unsigned long)
		TASK_TEST_ASYNC_PAYLOAD_LENGTH);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Buffers acquired ............... %lu / %lu",
		(unsigned long)
		p_report->buffers_acquired,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" Async requests submitted ....... %lu / %lu",
		(unsigned long)
		p_report->requests_submitted,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" Async requests completed ....... %lu / %lu",
		(unsigned long)
		p_report->requests_completed,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" DMA transfer starts ............ %lu / %lu",
		(unsigned long)
		p_report->dma_transfer_starts,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" DMA TX complete callbacks ...... %lu / %lu",
		(unsigned long)
		p_report->dma_tx_complete_callbacks,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" DMA/I2C error callbacks ........ %lu",
		(unsigned long)
		p_report->dma_error_callbacks);

	LOGGER_INFO(
		" DMA transfer timeouts .......... %lu",
		(unsigned long)
		p_report->transfer_timeouts);

	LOGGER_INFO(
		" DMA configuration errors ....... %lu",
		(unsigned long)
		p_report->dma_config_errors);

	LOGGER_INFO(
		" Queue peak pending .............. %lu / %lu",
		(unsigned long)
		p_report->queue_peak_pending,
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Pool take operations ........... %lu / %lu",
		(unsigned long)
		p_report->pool_take_operations,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" Pool release operations ........ %lu / %lu",
		(unsigned long)
		p_report->pool_release_operations,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" Pool peak blocks used .......... %lu / %lu",
		(unsigned long)
		p_report->pool_peak_blocks_used,
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);

	LOGGER_INFO(
		" Pool buffers free .............. %lu / %lu",
		(unsigned long)
		p_report->pool_buffers_free,
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);

	LOGGER_INFO(
		" Pool errors .................... %lu",
		(unsigned long)
		p_report->pool_errors);

	LOGGER_INFO(
		" Wait idle failures ............. %lu",
		(unsigned long)
		p_report->wait_idle_failures);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Async memory pool test ......... %s",
		task_test_result_text(
			p_report->valid));

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
}

static void task_test_burst_run(
	task_test_burst_report_t *p_report)
{
	/* Declare & Initialize Function variables */
	uint32_t index;
	uint32_t start_cycles;
	uint32_t producer_end_cycles;
	uint32_t completion_end_cycles;

	uint32_t gatekeeper_start;
	uint32_t dma_start_start;
	uint32_t dma_tx_complete_start;
	uint32_t dma_error_start;
	uint32_t timeout_start;
	uint32_t dma_config_error_start;

	uint8_t *p_buffers[TASK_TEST_BURST_TRANSACTIONS];

	i2c_driver_status_t status;

	if (NULL == p_report)
	{
		return;
	}

	(void)memset(p_report, 0, sizeof(*p_report));
	(void)memset(p_buffers, 0, sizeof(p_buffers));

	p_report->transactions_requested =
		TASK_TEST_BURST_TRANSACTIONS;

	p_report->payload_length =
		TASK_TEST_BURST_LENGTH;

	/*
	 * Acquire and prepare the four blocks before starting the timer.
	 * The comparison starts at the first transmission request.
	 */
	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		status = i2c_driver_memory_pool_acquire(
			&p_buffers[index],
			TASK_TEST_CPU_QUEUE_WAIT);

		if (I2C_DRIVER_STATUS_OK != status)
		{
			p_report->transactions_errors++;
			break;
		}

		(void)memset(
			p_buffers[index],
			TASK_TEST_CPU_IDLE_OUTPUT,
			TASK_TEST_BURST_LENGTH);
	}

	if (index != TASK_TEST_BURST_TRANSACTIONS)
	{
		for (index = 0ul;
			 index < TASK_TEST_BURST_TRANSACTIONS;
			 index++)
		{
			if (NULL != p_buffers[index])
			{
				(void)i2c_driver_memory_pool_release(
					p_buffers[index]);

				p_buffers[index] = NULL;
			}
		}

		p_report->pool_buffers_free =
			uxQueueMessagesWaiting(
				h_queue_i2c_memory_pool);

		return;
	}

	gatekeeper_start =
		g_task_i2c_gatekeeper_cnt;

	dma_start_start =
		g_task_i2c_gatekeeper_dma_start_cnt;

	dma_tx_complete_start =
		g_task_i2c_gatekeeper_dma_tx_cplt_isr_cnt;

	dma_error_start =
		g_task_i2c_gatekeeper_dma_error_isr_cnt;

	timeout_start =
		g_task_i2c_gatekeeper_timeout_cnt;

	dma_config_error_start =
		g_task_i2c_gatekeeper_dma_config_error_cnt;

	/*
	 * No scheduler suspension is used here. The producer submit time
	 * therefore reflects the actual interaction with the Gatekeeper.
	 */
	cycle_counter_init();
	start_cycles = cycle_counter_get();

	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		status = i2c_driver_transmit_async(
			TASK_TEST_CPU_DEVICE_ADDRESS,
			p_buffers[index],
			TASK_TEST_BURST_LENGTH,
			TASK_TEST_CPU_TRANSFER_TIMEOUT,
			TASK_TEST_CPU_QUEUE_WAIT);

		if (I2C_DRIVER_STATUS_OK == status)
		{
			p_report->transactions_submitted++;
			p_buffers[index] = NULL;
		}
		else
		{
			p_report->transactions_errors++;
		}
	}

	producer_end_cycles =
		cycle_counter_get();

	/* Return blocks whose requests could not be queued. */
	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		if (NULL != p_buffers[index])
		{
			(void)i2c_driver_memory_pool_release(
				p_buffers[index]);

			p_buffers[index] = NULL;
		}
	}

	status = i2c_driver_wait_idle(
		TASK_TEST_BURST_WAIT);

	completion_end_cycles =
		cycle_counter_get();

	p_report->wait_idle_ok =
		(I2C_DRIVER_STATUS_OK == status);

	p_report->producer_submit_us =
		task_test_cycles_to_us(
			(uint32_t)(
				producer_end_cycles -
				start_cycles));

	p_report->total_completion_us =
		task_test_cycles_to_us(
			(uint32_t)(
				completion_end_cycles -
				start_cycles));

	p_report->transactions_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_cnt -
			gatekeeper_start);

	p_report->dma_transfer_starts =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_start_cnt -
			dma_start_start);

	p_report->dma_tx_complete_callbacks =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_tx_cplt_isr_cnt -
			dma_tx_complete_start);

	p_report->dma_error_callbacks =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_error_isr_cnt -
			dma_error_start);

	p_report->transfer_timeouts =
		(uint32_t)(
			g_task_i2c_gatekeeper_timeout_cnt -
			timeout_start);

	p_report->dma_config_errors =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_config_error_cnt -
			dma_config_error_start);

	p_report->pool_buffers_free =
		uxQueueMessagesWaiting(
			h_queue_i2c_memory_pool);

	p_report->producer_released_early =
		(p_report->producer_submit_us <
		 p_report->total_completion_us);

	p_report->valid =
		(
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->transactions_submitted) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->transactions_completed) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->dma_transfer_starts) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->dma_tx_complete_callbacks) &&
			(0ul ==
			 p_report->transactions_errors) &&
			(0ul ==
			 p_report->dma_error_callbacks) &&
			(0ul ==
			 p_report->transfer_timeouts) &&
			(0ul ==
			 p_report->dma_config_errors) &&
			(true ==
			 p_report->wait_idle_ok) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT ==
			 p_report->pool_buffers_free)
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
		" Transactions submitted ......... %lu",
		(unsigned long)
		p_report->transactions_submitted);

	LOGGER_INFO(
		" Transactions completed ......... %lu / %lu",
		(unsigned long)
		p_report->transactions_completed,
		(unsigned long)
		TASK_TEST_BURST_TRANSACTIONS);

	LOGGER_INFO(
		" Transactions errors ............ %lu",
		(unsigned long)
		p_report->transactions_errors);

	LOGGER_INFO(
		" DMA transfer starts ............ %lu / %lu",
		(unsigned long)
		p_report->dma_transfer_starts,
		(unsigned long)
		TASK_TEST_BURST_TRANSACTIONS);

	LOGGER_INFO(
		" DMA TX complete callbacks ...... %lu / %lu",
		(unsigned long)
		p_report->dma_tx_complete_callbacks,
		(unsigned long)
		TASK_TEST_BURST_TRANSACTIONS);

	LOGGER_INFO(
		" DMA/I2C error callbacks ........ %lu",
		(unsigned long)
		p_report->dma_error_callbacks);

	LOGGER_INFO(
		" DMA transfer timeouts .......... %lu",
		(unsigned long)
		p_report->transfer_timeouts);

	LOGGER_INFO(
		" DMA configuration errors ....... %lu",
		(unsigned long)
		p_report->dma_config_errors);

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

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Pool buffers free .............. %lu / %lu",
		(unsigned long)
		p_report->pool_buffers_free,
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);

	LOGGER_INFO(
		" Wait driver idle ............... %s",
		task_test_result_text(
			p_report->wait_idle_ok));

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
