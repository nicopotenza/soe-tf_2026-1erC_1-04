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

#define TASK_TEST_DISPLAY_LINE_1		"    ACTIVIDAD 14    "
#define TASK_TEST_DISPLAY_LINE_2		" DEVICE DRIVER - RX "
#define TASK_TEST_DISPLAY_LINE_3		" VARIABLE LEN + DMA "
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

#define TASK_TEST_ASYNC_BURSTS                   100ul
#define TASK_TEST_ASYNC_BLOCKS_PER_BURST         I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT
#define TASK_TEST_ASYNC_PAYLOAD_LENGTH           I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE
#define TASK_TEST_ASYNC_WAIT                     (pdMS_TO_TICKS(5000ul))

#define TASK_TEST_BURST_WAIT                     (pdMS_TO_TICKS(5000ul))

#define TASK_TEST_VARIABLE_CASE_COUNT             7u
#define TASK_TEST_VARIABLE_MAX_LENGTH             256u
#define TASK_TEST_VARIABLE_WAIT                   (pdMS_TO_TICKS(5000ul))

#define TASK_TEST_EEPROM_SEGMENT_LENGTH           256u
#define TASK_TEST_EEPROM_PAGE_SIZE                16u
#define TASK_TEST_EEPROM_PAGE_TX_LENGTH           (TASK_TEST_EEPROM_PAGE_SIZE + 2u)
#define TASK_TEST_EEPROM_WRITE_CYCLE_WAIT         (pdMS_TO_TICKS(6ul))
#define TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS         \
	((TASK_TEST_EEPROM_SEGMENT_LENGTH + I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE - 1u) / \
	 I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE)
#define TASK_TEST_EEPROM_SEGMENT_TX_PAGES          \
	(TASK_TEST_EEPROM_SEGMENT_LENGTH / TASK_TEST_EEPROM_PAGE_SIZE)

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
	bool eeprom_readback_ok;
	bool rx_data_ok;
	bool rx_guard_ok;
	bool rx_argument_validation_ok;
	bool i2c_ok;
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
	bool data_valid;
	bool valid;
} task_test_cpu_report_t;

typedef struct
{
	uint32_t bytes_written;
	uint32_t bytes_read;

	uint32_t tx_pages_completed;
	uint32_t rx_chunks_completed;

	uint32_t dma_starts;
	uint32_t tx_dma_callbacks;
	uint32_t mem_rx_dma_callbacks;

	uint32_t pool_take_operations;
	uint32_t pool_release_operations;
	uint32_t pool_errors;

	UBaseType_t pool_buffers_free;

	bool write_ok;
	bool read_ok;
	bool data_valid;
	bool guard_valid;
	bool valid;
} task_test_eeprom_segment_report_t;

typedef struct
{
	uint32_t cases_requested;
	uint32_t cases_passed;
	uint32_t cases_failed;

	uint32_t bytes_requested;
	uint32_t physical_rx_requests;
	uint32_t dma_starts;
	uint32_t rx_dma_callbacks;

	uint32_t pool_take_operations;
	uint32_t pool_release_operations;
	uint32_t pool_errors;

	UBaseType_t pool_buffers_free;

	bool guard_valid;
	bool data_valid;
	bool valid;
} task_test_variable_rx_report_t;

typedef struct
{
	uint32_t bursts_requested;
	uint32_t requests_expected;
	uint32_t buffers_acquired;
	uint32_t requests_submitted;
	uint32_t requests_completed;
	uint32_t dma_starts;
	uint32_t rx_dma_completed;
	uint32_t transfer_errors;
	uint32_t data_errors;

	uint32_t pool_take_operations;
	uint32_t pool_release_operations;
	uint32_t pool_errors;
	uint32_t wait_idle_failures;

	UBaseType_t queue_peak_pending;
	UBaseType_t pool_buffers_free;
	uint32_t pool_peak_blocks_used;
	uint32_t async_pending_final;

	bool valid;
} task_test_async_pool_report_t;

typedef struct
{
	uint32_t transactions_requested;
	uint32_t transactions_submitted;
	uint32_t transactions_completed;
	uint32_t dma_starts;
	uint32_t rx_dma_completed;
	uint32_t transactions_errors;
	uint32_t transfer_errors;

	uint16_t payload_length;

	uint32_t producer_submit_us;
	uint32_t total_completion_us;

	UBaseType_t pool_buffers_free;
	uint32_t async_pending_final;

	bool wait_idle_ok;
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

static void task_test_eeprom_segment_run(
	task_test_eeprom_segment_report_t *p_report);

static void task_test_eeprom_segment_print_report(
	const task_test_eeprom_segment_report_t *p_report);

static void task_test_variable_rx_run(
	task_test_variable_rx_report_t *p_report);

static void task_test_variable_rx_print_report(
	const task_test_variable_rx_report_t *p_report);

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

static uint8_t
	task_test_rx_expected[TASK_EEPROM_TEST_DATA_LENGTH];

static uint8_t
	task_test_rx_guarded[TASK_EEPROM_TEST_DATA_LENGTH + 2u];

static task_test_cpu_report_t
	task_test_cpu_short_report;

static task_test_cpu_report_t
	task_test_cpu_block_report;

static uint8_t
	task_test_eeprom_segment_expected[TASK_TEST_EEPROM_SEGMENT_LENGTH];

static uint8_t
	task_test_eeprom_segment_guarded[TASK_TEST_EEPROM_SEGMENT_LENGTH + 2u];

static task_test_eeprom_segment_report_t
	task_test_eeprom_segment_report;

static const uint16_t
	task_test_variable_lengths[TASK_TEST_VARIABLE_CASE_COUNT] =
	{
		1u,
		32u,
		33u,
		64u,
		100u,
		150u,
		256u
	};

static uint8_t
	task_test_variable_guarded[TASK_TEST_VARIABLE_MAX_LENGTH + 2u];

static task_test_variable_rx_report_t
	task_test_variable_rx_report;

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

	/* Wait until display output and EEPROM pattern preparation are complete. */
	completion_received = task_test_wait_for_completion(&completion_bits);

	/*
	 * Run the Activity 14 reception-specific functional checks. The EEPROM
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
	 * Strong segmented-RX validation using non-repeating EEPROM data.
	 * A 256-byte incremental pattern is written in 16-byte EEPROM pages and
	 * then read back as one logical request. Internally the driver must perform
	 * eight 32-byte memory-read chunks and concatenate them in the right order.
	 */
	task_test_eeprom_segment_run(
		&task_test_eeprom_segment_report);

	task_test_eeprom_segment_print_report(
		&task_test_eeprom_segment_report);

	/*
	 * Activity 14-specific validation: one logical RX request may span any
	 * number of reusable 32-byte memory-pool blocks.
	 */
	task_test_variable_rx_run(
		&task_test_variable_rx_report);

	task_test_variable_rx_print_report(
		&task_test_variable_rx_report);

	/*
	 * Validate four simultaneous checked-out RX buffers and four queued
	 * asynchronous reception requests.
	 */
	task_test_async_pool_run(
		&task_test_async_pool_report);

	task_test_async_pool_print_report(
		&task_test_async_pool_report);

	/*
	 * Run the four-block burst test after the asynchronous stress test.
	 * The producer submits pool-backed RX requests without suspending the
	 * scheduler, so the measured submit time reflects the real scheduling.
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
	 * An interrupt-backed memory read performs the EEPROM random-read address phase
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

	/* Validate Activity 14 pool-backed interrupt preparation and reception. */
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

	/* Read pending items and available memory-pool blocks. */
	task_test_report.queue_display_pending = uxQueueMessagesWaiting(h_queue_display);
	task_test_report.queue_eeprom_pending = uxQueueMessagesWaiting(h_queue_eeprom);
	task_test_report.queue_i2c_pending = uxQueueMessagesWaiting(h_queue_i2c_driver);
	task_test_report.pool_buffers_free = uxQueueMessagesWaiting(h_queue_i2c_memory_pool);

	task_test_report.memory_pool_ok =
		((TASK_TEST_I2C_TOTAL_EXPECTED == g_i2c_driver_pool_take_cnt) &&
		 (TASK_TEST_I2C_TOTAL_EXPECTED == g_i2c_driver_pool_release_cnt) &&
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
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" DEVICE DRIVER TEST REPORT");
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" Activity ....................... 14");
	LOGGER_INFO(" Operation ...................... RECEPTION");
	LOGGER_INFO(" Transfer mode .................. DMA");
	LOGGER_INFO(" Receive length ................. VARIABLE");
	LOGGER_INFO(" Memory pool .................... YES");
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

	LOGGER_INFO(" Pool blocks .................... %lu x %lu bytes",
				(unsigned long)I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT,
				(unsigned long)I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE);
	LOGGER_INFO(" Pool take operations ........... %lu / %lu",
				(unsigned long)g_i2c_driver_pool_take_cnt,
				(unsigned long)TASK_TEST_I2C_TOTAL_EXPECTED);
	LOGGER_INFO(" Pool release operations ........ %lu / %lu",
				(unsigned long)g_i2c_driver_pool_release_cnt,
				(unsigned long)TASK_TEST_I2C_TOTAL_EXPECTED);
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

static void task_test_eeprom_segment_run(
	task_test_eeprom_segment_report_t *p_report)
{
	/* Declare & Initialize Function variables */
	uint8_t tx_buffer[TASK_TEST_EEPROM_PAGE_TX_LENGTH];

	uint16_t page;
	uint16_t index;
	uint16_t memory_address;

	uint32_t tx_start;
	uint32_t rx_start;
	uint32_t dma_start_start;
	uint32_t tx_dma_start;
	uint32_t mem_rx_dma_start;
	uint32_t take_start;
	uint32_t release_start;
	uint32_t pool_error_start;

	i2c_driver_status_t status;

	if (NULL == p_report)
	{
		return;
	}

	(void)memset(
		p_report,
		0,
		sizeof(*p_report));

	/* Build a non-repeating 0x00..0xFF pattern. */
	for (index = 0u;
		 index < TASK_TEST_EEPROM_SEGMENT_LENGTH;
		 index++)
	{
		task_test_eeprom_segment_expected[index] =
			(uint8_t)index;
	}

	(void)memset(
		task_test_eeprom_segment_guarded,
		0,
		sizeof(task_test_eeprom_segment_guarded));

	task_test_eeprom_segment_guarded[0] =
		TASK_TEST_RX_GUARD_PRE;

	task_test_eeprom_segment_guarded[
		TASK_TEST_EEPROM_SEGMENT_LENGTH + 1u] =
		TASK_TEST_RX_GUARD_POST;

	tx_start =
		g_task_i2c_gatekeeper_tx_cnt;

	rx_start =
		g_task_i2c_gatekeeper_rx_cnt;

	dma_start_start =
		g_task_i2c_gatekeeper_dma_start_cnt;

	tx_dma_start =
		g_task_i2c_gatekeeper_tx_dma_cplt_cnt;

	mem_rx_dma_start =
		g_task_i2c_gatekeeper_mem_rx_dma_cplt_cnt;

	take_start =
		g_i2c_driver_pool_take_cnt;

	release_start =
		g_i2c_driver_pool_release_cnt;

	pool_error_start =
		g_i2c_driver_pool_error_cnt;

	p_report->write_ok = true;

	/*
	 * Program the EEPROM in 16-byte pages. The two leading bytes are the
	 * 16-bit internal memory address already validated on this hardware.
	 */
	for (page = 0u;
		 page < TASK_TEST_EEPROM_SEGMENT_TX_PAGES;
		 page++)
	{
		memory_address =
			(uint16_t)(
				TASK_TEST_EEPROM_ADDRESS +
				(page * TASK_TEST_EEPROM_PAGE_SIZE));

		tx_buffer[0] =
			(uint8_t)(memory_address >> 8u);

		tx_buffer[1] =
			(uint8_t)memory_address;

		(void)memcpy(
			&tx_buffer[2],
			&task_test_eeprom_segment_expected[
				page * TASK_TEST_EEPROM_PAGE_SIZE],
			TASK_TEST_EEPROM_PAGE_SIZE);

		status =
			i2c_driver_transmit(
				TASK_TEST_EEPROM_DEVICE_ADDRESS_BASE,
				tx_buffer,
				TASK_TEST_EEPROM_PAGE_TX_LENGTH,
				TASK_TEST_CPU_TRANSFER_TIMEOUT,
				TASK_TEST_QUEUE_WAIT);

		if (I2C_DRIVER_STATUS_OK != status)
		{
			p_report->write_ok = false;
			break;
		}

		p_report->bytes_written +=
			TASK_TEST_EEPROM_PAGE_SIZE;

		vTaskDelay(
			TASK_TEST_EEPROM_WRITE_CYCLE_WAIT);
	}

	p_report->tx_pages_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_tx_cnt -
			tx_start);

	/*
	 * Perform one logical 256-byte read. Activity 14 must split this internally
	 * into eight 32-byte HAL_I2C_Mem_Read_IT() operations, copying every
	 * completed block into its corresponding final-buffer offset before the
	 * pool block is released and reused.
	 */
	if (true == p_report->write_ok)
	{
		status =
			i2c_driver_memory_read(
				TASK_TEST_EEPROM_DEVICE_ADDRESS_BASE,
				TASK_TEST_EEPROM_ADDRESS,
				&task_test_eeprom_segment_guarded[1],
				TASK_TEST_EEPROM_SEGMENT_LENGTH,
				TASK_TEST_CPU_TRANSFER_TIMEOUT,
				TASK_TEST_QUEUE_WAIT);

		p_report->read_ok =
			(I2C_DRIVER_STATUS_OK == status);

		if (true == p_report->read_ok)
		{
			p_report->bytes_read =
				TASK_TEST_EEPROM_SEGMENT_LENGTH;
		}
	}

	p_report->rx_chunks_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_cnt -
			rx_start);

	p_report->dma_starts =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_start_cnt -
			dma_start_start);

	p_report->tx_dma_callbacks =
		(uint32_t)(
			g_task_i2c_gatekeeper_tx_dma_cplt_cnt -
			tx_dma_start);

	p_report->mem_rx_dma_callbacks =
		(uint32_t)(
			g_task_i2c_gatekeeper_mem_rx_dma_cplt_cnt -
			mem_rx_dma_start);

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

	p_report->pool_buffers_free =
		uxQueueMessagesWaiting(
			h_queue_i2c_memory_pool);

	p_report->data_valid =
		(
			(true == p_report->read_ok) &&
			(0 == memcmp(
				&task_test_eeprom_segment_guarded[1],
				task_test_eeprom_segment_expected,
				TASK_TEST_EEPROM_SEGMENT_LENGTH))
		);

	p_report->guard_valid =
		(
			(TASK_TEST_RX_GUARD_PRE ==
			 task_test_eeprom_segment_guarded[0]) &&
			(TASK_TEST_RX_GUARD_POST ==
			 task_test_eeprom_segment_guarded[
				TASK_TEST_EEPROM_SEGMENT_LENGTH + 1u])
		);

	p_report->valid =
		(
			(true ==
			 p_report->write_ok) &&
			(true ==
			 p_report->read_ok) &&
			(TASK_TEST_EEPROM_SEGMENT_LENGTH ==
			 p_report->bytes_written) &&
			(TASK_TEST_EEPROM_SEGMENT_LENGTH ==
			 p_report->bytes_read) &&
			(TASK_TEST_EEPROM_SEGMENT_TX_PAGES ==
			 p_report->tx_pages_completed) &&
			(TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS ==
			 p_report->rx_chunks_completed) &&
			((TASK_TEST_EEPROM_SEGMENT_TX_PAGES +
			  TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS) ==
			 p_report->dma_starts) &&
			(TASK_TEST_EEPROM_SEGMENT_TX_PAGES ==
			 p_report->tx_dma_callbacks) &&
			(TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS ==
			 p_report->mem_rx_dma_callbacks) &&
			((TASK_TEST_EEPROM_SEGMENT_TX_PAGES +
			  TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS) ==
			 p_report->pool_take_operations) &&
			((TASK_TEST_EEPROM_SEGMENT_TX_PAGES +
			  TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS) ==
			 p_report->pool_release_operations) &&
			(0ul ==
			 p_report->pool_errors) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT ==
			 p_report->pool_buffers_free) &&
			(true ==
			 p_report->data_valid) &&
			(true ==
			 p_report->guard_valid)
		);
}

static void task_test_eeprom_segment_print_report(
	const task_test_eeprom_segment_report_t *p_report)
{
	if (NULL == p_report)
	{
		return;
	}

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" EEPROM SEGMENTED RX TEST");
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);

	LOGGER_INFO(
		" Pattern ......................... 0x00 .. 0xFF");

	LOGGER_INFO(
		" Logical read length ............. %lu bytes",
		(unsigned long)
		TASK_TEST_EEPROM_SEGMENT_LENGTH);

	LOGGER_INFO(
		" Pool block size ................. %lu bytes",
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Bytes written ................... %lu / %lu",
		(unsigned long)
		p_report->bytes_written,
		(unsigned long)
		TASK_TEST_EEPROM_SEGMENT_LENGTH);

	LOGGER_INFO(
		" EEPROM write pages .............. %lu / %lu",
		(unsigned long)
		p_report->tx_pages_completed,
		(unsigned long)
		TASK_TEST_EEPROM_SEGMENT_TX_PAGES);

	LOGGER_INFO(
		" DMA starts ...................... %lu / %lu",
		(unsigned long)
		p_report->dma_starts,
		(unsigned long)
		(TASK_TEST_EEPROM_SEGMENT_TX_PAGES +
		 TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS));

	LOGGER_INFO(
		" TX DMA callbacks ................ %lu / %lu",
		(unsigned long)
		p_report->tx_dma_callbacks,
		(unsigned long)
		TASK_TEST_EEPROM_SEGMENT_TX_PAGES);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Bytes read ...................... %lu / %lu",
		(unsigned long)
		p_report->bytes_read,
		(unsigned long)
		TASK_TEST_EEPROM_SEGMENT_LENGTH);

	LOGGER_INFO(
		" Physical MEM RX chunks .......... %lu / %lu",
		(unsigned long)
		p_report->rx_chunks_completed,
		(unsigned long)
		TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS);

	LOGGER_INFO(
		" MEM RX DMA callbacks ............ %lu / %lu",
		(unsigned long)
		p_report->mem_rx_dma_callbacks,
		(unsigned long)
		TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Pool take operations ............ %lu / %lu",
		(unsigned long)
		p_report->pool_take_operations,
		(unsigned long)
		(TASK_TEST_EEPROM_SEGMENT_TX_PAGES +
		 TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS));

	LOGGER_INFO(
		" Pool release operations ......... %lu / %lu",
		(unsigned long)
		p_report->pool_release_operations,
		(unsigned long)
		(TASK_TEST_EEPROM_SEGMENT_TX_PAGES +
		 TASK_TEST_EEPROM_SEGMENT_RX_CHUNKS));

	LOGGER_INFO(
		" Pool buffers free ............... %lu / %lu",
		(unsigned long)
		p_report->pool_buffers_free,
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);

	LOGGER_INFO(
		" Pool errors ..................... %lu",
		(unsigned long)
		p_report->pool_errors);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Exact byte order ................ %s",
		task_test_result_text(
			p_report->data_valid));

	LOGGER_INFO(
		" RX guard bytes .................. %s",
		task_test_result_text(
			p_report->guard_valid));

	LOGGER_INFO(
		" Segmented EEPROM RX result ...... %s",
		task_test_result_text(
			p_report->valid));

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
}

static void task_test_variable_rx_run(
	task_test_variable_rx_report_t *p_report)
{
	/* Declare & Initialize Function variables */
	bool setup_ok;
	bool case_data_valid;
	bool case_guard_valid;

	uint8_t expected_value;

	uint16_t length;

	uint32_t case_index;
	uint32_t expected_chunks;

	uint32_t rx_start;
	uint32_t dma_start_start;
	uint32_t rx_dma_start;
	uint32_t take_start;
	uint32_t release_start;
	uint32_t pool_error_start;

	i2c_driver_status_t status;

	if (NULL == p_report)
	{
		return;
	}

	(void)memset(
		p_report,
		0,
		sizeof(*p_report));

	p_report->cases_requested =
		TASK_TEST_VARIABLE_CASE_COUNT;

	p_report->guard_valid = true;
	p_report->data_valid = true;

	/*
	 * Prepare a stable PCF8574 read value outside the measured/counted
	 * variable-length test. The following logical requests use runtime lengths
	 * that may be much larger than one 32-byte memory-pool block.
	 */
	setup_ok =
		task_test_prepare_pcf8574_read(
			&expected_value);

	if (false == setup_ok)
	{
		return;
	}

	rx_start =
		g_task_i2c_gatekeeper_rx_cnt;

	dma_start_start =
		g_task_i2c_gatekeeper_dma_start_cnt;

	rx_dma_start =
		g_task_i2c_gatekeeper_rx_dma_cplt_cnt;

	take_start =
		g_i2c_driver_pool_take_cnt;

	release_start =
		g_i2c_driver_pool_release_cnt;

	pool_error_start =
		g_i2c_driver_pool_error_cnt;

	expected_chunks = 0ul;

	for (case_index = 0ul;
		 case_index < TASK_TEST_VARIABLE_CASE_COUNT;
		 case_index++)
	{
		length =
			task_test_variable_lengths[case_index];

		p_report->bytes_requested +=
			(uint32_t)length;

		expected_chunks +=
			(
				((uint32_t)length +
				 (uint32_t)I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE -
				 1ul) /
				(uint32_t)I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE
			);

		(void)memset(
			task_test_variable_guarded,
			0,
			sizeof(task_test_variable_guarded));

		task_test_variable_guarded[0] =
			TASK_TEST_RX_GUARD_PRE;

		task_test_variable_guarded[length + 1u] =
			TASK_TEST_RX_GUARD_POST;

		status =
			i2c_driver_receive(
				TASK_TEST_CPU_DEVICE_ADDRESS,
				&task_test_variable_guarded[1],
				length,
				TASK_TEST_CPU_TRANSFER_TIMEOUT,
				TASK_TEST_CPU_QUEUE_WAIT);

		case_data_valid =
			(
				(I2C_DRIVER_STATUS_OK == status) &&
				task_test_buffer_is_value(
					&task_test_variable_guarded[1],
					length,
					expected_value)
			);

		case_guard_valid =
			(
				(TASK_TEST_RX_GUARD_PRE ==
				 task_test_variable_guarded[0]) &&
				(TASK_TEST_RX_GUARD_POST ==
				 task_test_variable_guarded[length + 1u])
			);

		if (false == case_data_valid)
		{
			p_report->data_valid = false;
		}

		if (false == case_guard_valid)
		{
			p_report->guard_valid = false;
		}

		if (case_data_valid &&
			case_guard_valid)
		{
			p_report->cases_passed++;
		}
		else
		{
			p_report->cases_failed++;
		}
	}

	p_report->physical_rx_requests =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_cnt -
			rx_start);

	p_report->dma_starts =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_start_cnt -
			dma_start_start);

	p_report->rx_dma_callbacks =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_dma_cplt_cnt -
			rx_dma_start);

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

	p_report->pool_buffers_free =
		uxQueueMessagesWaiting(
			h_queue_i2c_memory_pool);

	p_report->valid =
		(
			(TASK_TEST_VARIABLE_CASE_COUNT ==
			 p_report->cases_passed) &&
			(0ul ==
			 p_report->cases_failed) &&
			(expected_chunks ==
			 p_report->physical_rx_requests) &&
			(expected_chunks ==
			 p_report->dma_starts) &&
			(expected_chunks ==
			 p_report->rx_dma_callbacks) &&
			(expected_chunks ==
			 p_report->pool_take_operations) &&
			(expected_chunks ==
			 p_report->pool_release_operations) &&
			(0ul ==
			 p_report->pool_errors) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT ==
			 p_report->pool_buffers_free) &&
			(true ==
			 p_report->guard_valid) &&
			(true ==
			 p_report->data_valid)
		);
}

static void task_test_variable_rx_print_report(
	const task_test_variable_rx_report_t *p_report)
{
	uint32_t index;

	if (NULL == p_report)
	{
		return;
	}

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
	LOGGER_INFO(" VARIABLE-LENGTH RX TEST");
	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);

	LOGGER_INFO(
		" Cases requested ................ %lu",
		(unsigned long)
		p_report->cases_requested);

	LOGGER_INFO(
		" Cases passed ................... %lu",
		(unsigned long)
		p_report->cases_passed);

	LOGGER_INFO(
		" Cases failed ................... %lu",
		(unsigned long)
		p_report->cases_failed);

	LOGGER_INFO(
		" Total logical bytes ............ %lu",
		(unsigned long)
		p_report->bytes_requested);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	for (index = 0ul;
		 index < TASK_TEST_VARIABLE_CASE_COUNT;
		 index++)
	{
		LOGGER_INFO(
			" Runtime length [%lu] ............. %lu bytes",
			(unsigned long)index,
			(unsigned long)
			task_test_variable_lengths[index]);
	}

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Pool block size ................ %lu bytes",
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_SIZE);

	LOGGER_INFO(
		" Physical RX requests ........... %lu",
		(unsigned long)
		p_report->physical_rx_requests);

	LOGGER_INFO(
		" DMA starts ..................... %lu",
		(unsigned long)
		p_report->dma_starts);

	LOGGER_INFO(
		" RX DMA callbacks ............... %lu",
		(unsigned long)
		p_report->rx_dma_callbacks);

	LOGGER_INFO(
		" Pool take operations ........... %lu",
		(unsigned long)
		p_report->pool_take_operations);

	LOGGER_INFO(
		" Pool release operations ........ %lu",
		(unsigned long)
		p_report->pool_release_operations);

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

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" RX data valid .................. %s",
		task_test_result_text(
			p_report->data_valid));

	LOGGER_INFO(
		" RX guard bytes ................. %s",
		task_test_result_text(
			p_report->guard_valid));

	LOGGER_INFO(
		" Variable-length RX result ...... %s",
		task_test_result_text(
			p_report->valid));

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
}

static void task_test_async_pool_run(
	task_test_async_pool_report_t *p_report)
{
	/* Declare & Initialize Function variables */
	bool setup_ok;
	bool burst_valid;
	bool submitted[TASK_TEST_ASYNC_BLOCKS_PER_BURST];

	uint8_t expected_value;
	uint8_t *p_buffers[TASK_TEST_ASYNC_BLOCKS_PER_BURST];

	uint32_t burst;
	uint32_t index;

	uint32_t rx_start;
	uint32_t dma_start_start;
	uint32_t rx_dma_start;
	uint32_t error_start;
	uint32_t take_start;
	uint32_t release_start;
	uint32_t pool_error_start;

	UBaseType_t queue_pending;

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

	/*
	 * Read the PCF8574 reference value before taking diagnostic snapshots.
	 * These preparation transfers are not part of the asynchronous-pool test.
	 */
	setup_ok =
		task_test_prepare_pcf8574_read(
			&expected_value);

	if (false == setup_ok)
	{
		return;
	}

	rx_start =
		g_task_i2c_gatekeeper_rx_cnt;

	dma_start_start =
		g_task_i2c_gatekeeper_dma_start_cnt;

	rx_dma_start =
		g_task_i2c_gatekeeper_rx_dma_cplt_cnt;

	error_start =
		g_task_i2c_gatekeeper_error_cnt;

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

		(void)memset(
			p_buffers,
			0,
			sizeof(p_buffers));

		(void)memset(
			submitted,
			0,
			sizeof(submitted));

		/* Acquire all four RX buffers before submitting any request. */
		for (index = 0ul;
			 index < TASK_TEST_ASYNC_BLOCKS_PER_BURST;
			 index++)
		{
			status =
				i2c_driver_memory_pool_acquire(
					&p_buffers[index],
					TASK_TEST_CPU_QUEUE_WAIT);

			if (I2C_DRIVER_STATUS_OK != status)
			{
				burst_valid = false;
				break;
			}

			p_report->buffers_acquired++;

			(void)memset(
				p_buffers[index],
				0,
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
				}
			}

			break;
		}

		/*
		 * Suspend scheduling only around the four non-blocking queue sends.
		 * This guarantees that queue occupancy can reach 4/4 without making
		 * a blocking API call while the scheduler is suspended.
		 */
		vTaskSuspendAll();

		for (index = 0ul;
			 index < TASK_TEST_ASYNC_BLOCKS_PER_BURST;
			 index++)
		{
			status =
				i2c_driver_receive_async(
					TASK_TEST_CPU_DEVICE_ADDRESS,
					p_buffers[index],
					TASK_TEST_ASYNC_PAYLOAD_LENGTH,
					TASK_TEST_CPU_TRANSFER_TIMEOUT,
					0u);

			if (I2C_DRIVER_STATUS_OK == status)
			{
				submitted[index] = true;
				p_report->requests_submitted++;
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

		status =
			i2c_driver_wait_idle(
				TASK_TEST_ASYNC_WAIT);

		if (I2C_DRIVER_STATUS_OK != status)
		{
			p_report->wait_idle_failures++;
			burst_valid = false;
		}

		/*
		 * Once the driver is idle, the caller may inspect the completed RX
		 * blocks and then return its ownership to the pool.
		 */
		for (index = 0ul;
			 index < TASK_TEST_ASYNC_BLOCKS_PER_BURST;
			 index++)
		{
			if ((true == submitted[index]) &&
				(false == task_test_buffer_is_value(
					p_buffers[index],
					TASK_TEST_ASYNC_PAYLOAD_LENGTH,
					expected_value)))
			{
				p_report->data_errors++;
				burst_valid = false;
			}

			if (NULL != p_buffers[index])
			{
				if (pdPASS !=
					i2c_driver_memory_pool_release(
						p_buffers[index]))
				{
					burst_valid = false;
				}
			}
		}

		if (false == burst_valid)
		{
			break;
		}
	}

	status =
		i2c_driver_wait_idle(
			TASK_TEST_ASYNC_WAIT);

	if (I2C_DRIVER_STATUS_OK != status)
	{
		p_report->wait_idle_failures++;
	}

	p_report->requests_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_cnt -
			rx_start);

	p_report->dma_starts =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_start_cnt -
			dma_start_start);

	p_report->rx_dma_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_dma_cplt_cnt -
			rx_dma_start);

	p_report->transfer_errors =
		(uint32_t)(
			g_task_i2c_gatekeeper_error_cnt -
			error_start);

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

	taskENTER_CRITICAL();
	p_report->async_pending_final =
		g_i2c_driver_async_pending_cnt;
	taskEXIT_CRITICAL();

	p_report->valid =
		(
			(p_report->requests_expected ==
			 p_report->buffers_acquired) &&
			(p_report->requests_expected ==
			 p_report->requests_submitted) &&
			(p_report->requests_expected ==
			 p_report->requests_completed) &&
			(p_report->requests_expected ==
			 p_report->dma_starts) &&
			(p_report->requests_expected ==
			 p_report->rx_dma_completed) &&
			(0ul ==
			 p_report->transfer_errors) &&
			(0ul ==
			 p_report->data_errors) &&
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
			 p_report->pool_buffers_free) &&
			(0ul ==
			 p_report->async_pending_final)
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
	LOGGER_INFO(" ASYNC RX MEMORY POOL TEST");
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
		" Async RX requests submitted .... %lu / %lu",
		(unsigned long)
		p_report->requests_submitted,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" Async RX requests completed .... %lu / %lu",
		(unsigned long)
		p_report->requests_completed,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" DMA starts ..................... %lu / %lu",
		(unsigned long)
		p_report->dma_starts,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" RX DMA callbacks ............... %lu / %lu",
		(unsigned long)
		p_report->rx_dma_completed,
		(unsigned long)
		p_report->requests_expected);

	LOGGER_INFO(
		" Transfer errors ................ %lu",
		(unsigned long)
		p_report->transfer_errors);

	LOGGER_INFO(
		" RX data errors ................. %lu",
		(unsigned long)
		p_report->data_errors);

	LOGGER_INFO(
		" Queue peak pending ............. %lu / %lu",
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
		" Async pending final ............ %lu",
		(unsigned long)
		p_report->async_pending_final);

	LOGGER_INFO(
		" Wait idle failures ............. %lu",
		(unsigned long)
		p_report->wait_idle_failures);

	LOGGER_INFO(TASK_TEST_REPORT_SUBSEPARATOR);

	LOGGER_INFO(
		" Async RX memory pool test ...... %s",
		task_test_result_text(
			p_report->valid));

	LOGGER_INFO(TASK_TEST_REPORT_SEPARATOR);
}

static void task_test_burst_run(
	task_test_burst_report_t *p_report)
{
	/* Declare & Initialize Function variables */
	bool setup_ok;
	bool submitted[TASK_TEST_BURST_TRANSACTIONS];

	uint8_t expected_value;
	uint8_t *p_buffers[TASK_TEST_BURST_TRANSACTIONS];

	uint32_t index;
	uint32_t start_cycles;
	uint32_t producer_end_cycles;
	uint32_t completion_end_cycles;

	uint32_t rx_start;
	uint32_t dma_start_start;
	uint32_t rx_dma_start;
	uint32_t error_start;

	i2c_driver_status_t status;

	if (NULL == p_report)
	{
		return;
	}

	(void)memset(p_report, 0, sizeof(*p_report));
	(void)memset(p_buffers, 0, sizeof(p_buffers));
	(void)memset(submitted, 0, sizeof(submitted));

	p_report->transactions_requested =
		TASK_TEST_BURST_TRANSACTIONS;

	p_report->payload_length =
		TASK_TEST_BURST_LENGTH;

	/* Prepare the RX reference before taking all four pool blocks. */
	setup_ok =
		task_test_prepare_pcf8574_read(
			&expected_value);

	if (false == setup_ok)
	{
		return;
	}

	/* Acquire and prepare all four blocks before starting the timer. */
	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		status =
			i2c_driver_memory_pool_acquire(
				&p_buffers[index],
				TASK_TEST_CPU_QUEUE_WAIT);

		if (I2C_DRIVER_STATUS_OK != status)
		{
			p_report->transactions_errors++;
			break;
		}

		(void)memset(
			p_buffers[index],
			0,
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
			}
		}

		p_report->pool_buffers_free =
			uxQueueMessagesWaiting(
				h_queue_i2c_memory_pool);

		return;
	}

	rx_start =
		g_task_i2c_gatekeeper_rx_cnt;

	dma_start_start =
		g_task_i2c_gatekeeper_dma_start_cnt;

	rx_dma_start =
		g_task_i2c_gatekeeper_rx_dma_cplt_cnt;

	error_start =
		g_task_i2c_gatekeeper_error_cnt;

	/*
	 * No scheduler suspension is used here. The producer submit time therefore
	 * measures the real interaction between the producer and interrupt Gatekeeper.
	 */
	cycle_counter_init();
	start_cycles = cycle_counter_get();

	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		status =
			i2c_driver_receive_async(
				TASK_TEST_CPU_DEVICE_ADDRESS,
				p_buffers[index],
				TASK_TEST_BURST_LENGTH,
				TASK_TEST_CPU_TRANSFER_TIMEOUT,
				TASK_TEST_CPU_QUEUE_WAIT);

		if (I2C_DRIVER_STATUS_OK == status)
		{
			submitted[index] = true;
			p_report->transactions_submitted++;
		}
		else
		{
			p_report->transactions_errors++;
		}
	}

	producer_end_cycles =
		cycle_counter_get();

	status =
		i2c_driver_wait_idle(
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
			g_task_i2c_gatekeeper_rx_cnt -
			rx_start);

	p_report->dma_starts =
		(uint32_t)(
			g_task_i2c_gatekeeper_dma_start_cnt -
			dma_start_start);

	p_report->rx_dma_completed =
		(uint32_t)(
			g_task_i2c_gatekeeper_rx_dma_cplt_cnt -
			rx_dma_start);

	p_report->transfer_errors =
		(uint32_t)(
			g_task_i2c_gatekeeper_error_cnt -
			error_start);

	p_report->producer_released_early =
		(p_report->producer_submit_us <
		 p_report->total_completion_us);

	p_report->data_valid = true;

	/* Validate completed RX data before returning the blocks to the pool. */
	for (index = 0ul;
		 index < TASK_TEST_BURST_TRANSACTIONS;
		 index++)
	{
		if ((true == submitted[index]) &&
			(false == task_test_buffer_is_value(
				p_buffers[index],
				TASK_TEST_BURST_LENGTH,
				expected_value)))
		{
			p_report->data_valid = false;
		}

		if (NULL != p_buffers[index])
		{
			if (pdPASS !=
				i2c_driver_memory_pool_release(
					p_buffers[index]))
			{
				p_report->transactions_errors++;
			}
		}
	}

	p_report->pool_buffers_free =
		uxQueueMessagesWaiting(
			h_queue_i2c_memory_pool);

	taskENTER_CRITICAL();
	p_report->async_pending_final =
		g_i2c_driver_async_pending_cnt;
	taskEXIT_CRITICAL();

	p_report->valid =
		(
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->transactions_submitted) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->transactions_completed) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->dma_starts) &&
			(TASK_TEST_BURST_TRANSACTIONS ==
			 p_report->rx_dma_completed) &&
			(0ul ==
			 p_report->transactions_errors) &&
			(0ul ==
			 p_report->transfer_errors) &&
			(true ==
			 p_report->wait_idle_ok) &&
			(true ==
			 p_report->data_valid) &&
			(I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT ==
			 p_report->pool_buffers_free) &&
			(0ul ==
			 p_report->async_pending_final)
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
		" DMA starts ..................... %lu / %lu",
		(unsigned long)
		p_report->dma_starts,
		(unsigned long)
		TASK_TEST_BURST_TRANSACTIONS);

	LOGGER_INFO(
		" RX DMA callbacks ............... %lu / %lu",
		(unsigned long)
		p_report->rx_dma_completed,
		(unsigned long)
		TASK_TEST_BURST_TRANSACTIONS);

	LOGGER_INFO(
		" Transactions errors ............ %lu",
		(unsigned long)
		p_report->transactions_errors);

	LOGGER_INFO(
		" Transfer errors ................ %lu",
		(unsigned long)
		p_report->transfer_errors);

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
		" Pool buffers free .............. %lu / %lu",
		(unsigned long)
		p_report->pool_buffers_free,
		(unsigned long)
		I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT);

	LOGGER_INFO(
		" Async pending final ............ %lu",
		(unsigned long)
		p_report->async_pending_final);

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
