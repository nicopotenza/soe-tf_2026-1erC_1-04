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
#include "app_it.h"
#include "task_test.h"
#include "task_display.h"
#include "task_eeprom.h"
#include "i2c_driver.h"
#include "task_i2c_gatekeeper.h"

/********************** macros and definitions *******************************/
#define G_APP_CNT_INI					0ul
#define G_APP_TASK_CNT_INI				0ul
#define G_APP_TICK_CNT_INI				0ul
#define G_TASK_IDLE_CNT_INI				0ul
#define G_APP_STACK_OVERFLOW_CNT_INI	0ul
#define G_TASKS_CNT_INI					0ul

#define APP_QUEUE_DISPLAY_LENGTH		4ul
#define APP_QUEUE_EEPROM_LENGTH			4ul
#define APP_QUEUE_I2C_DRIVER_LENGTH		4ul
#define APP_QUEUE_I2C_MEMORY_POOL_LENGTH	I2C_DRIVER_MEMORY_POOL_BLOCK_COUNT

#define APP_TASK_TEST_PRIORITY			(tskIDLE_PRIORITY + 1ul)
#define APP_TASK_DEVICE_PRIORITY		(tskIDLE_PRIORITY + 2ul)
#define APP_TASK_GATEKEEPER_PRIORITY	(tskIDLE_PRIORITY + 3ul)

#define APP_TASK_DEVICE_STACK_SIZE		(configMINIMAL_STACK_SIZE + (configMINIMAL_STACK_SIZE / 2ul))
#define APP_TASK_GATEKEEPER_STACK_SIZE	(configMINIMAL_STACK_SIZE + (configMINIMAL_STACK_SIZE / 2ul))
#define APP_TASK_TEST_STACK_SIZE		(configMINIMAL_STACK_SIZE + (configMINIMAL_STACK_SIZE / 2ul))

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/
const char *p_app	= "RTOS - Event-Triggered Systems (ETS)";
const char *p_app_	= "SOE-TF_08-application: Device Driver";
const char *p_app__	= "(Source => TA149 - Sistemas Operativos Embebidos)";

/********************** external data declaration ****************************/
uint32_t g_app_cnt;
uint32_t g_app_task_cnt;
volatile uint32_t g_app_tick_cnt;
volatile uint32_t g_task_idle_cnt;
uint32_t g_app_stack_overflow_cnt;

uint32_t g_tasks_cnt;

/* Declare a variable of type QueueHandle_t. This is used to reference queues*/
QueueHandle_t h_queue_display;
QueueHandle_t h_queue_eeprom;
QueueHandle_t h_queue_i2c_driver;
QueueHandle_t h_queue_i2c_memory_pool;

/* Declare a variable of type SemaphoreHandle_t (binary or counting) or mutex.
 * This is used to reference the semaphore that is used to synchronize a thread
 * with other thread or to ensure mutual exclusive access to...*/

/* Declare a variable of type TaskHandle_t. This is used to reference threads. */
TaskHandle_t h_task_test;
TaskHandle_t h_task_display;
TaskHandle_t h_task_eeprom;
TaskHandle_t h_task_i2c_gatekeeper;

/********************** external functions definition ************************/
void app_init(void)
{
	/* Declare & Initialize App variables */
	g_app_cnt = G_APP_CNT_INI;
	g_app_task_cnt = G_APP_TASK_CNT_INI;
	g_app_tick_cnt = G_APP_TICK_CNT_INI;
	g_task_idle_cnt = G_TASK_IDLE_CNT_INI;
	g_app_stack_overflow_cnt = G_APP_STACK_OVERFLOW_CNT_INI;

	g_tasks_cnt = G_TASKS_CNT_INI;

	/* Print out: Application Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("%s is running - Tick [mS] = %lu", GET_NAME(app_init), xTaskGetTickCount());

	LOGGER_INFO(" %s is a %s", GET_NAME(app), p_app);
	LOGGER_INFO(" %s is a %s", GET_NAME(app), p_app_);
	LOGGER_INFO(" %s is a %s", GET_NAME(app), p_app__);

	/* Before a queue or semaphore (binary or counting) or mutex is used it must
	 * be explicitly created.
	 *
	 * Check the queue or semaphore (binary or counting) or mutex was created
	 * successfully.
	 *
	 * Add queue or semaphore (binary or counting) or mutex to registry. */

	/* Create queue used to send commands to the display task. */
	h_queue_display = xQueueCreate(APP_QUEUE_DISPLAY_LENGTH,
								  sizeof(task_display_cmd_t));

	/* Check the queue was created successfully. */
	configASSERT(NULL != h_queue_display);

	/* Add queue to registry. */
	vQueueAddToRegistry(h_queue_display, "Display Commands");

	/* Create queue used to send commands to the EEPROM task. */
	h_queue_eeprom = xQueueCreate(APP_QUEUE_EEPROM_LENGTH,
								 sizeof(task_eeprom_cmd_t));

	/* Check the queue was created successfully. */
	configASSERT(NULL != h_queue_eeprom);

	/* Add queue to registry. */
	vQueueAddToRegistry(h_queue_eeprom, "EEPROM Commands");

	/* Create queue used to hold pointers to free I2C memory-pool blocks. */
	h_queue_i2c_memory_pool = xQueueCreate(APP_QUEUE_I2C_MEMORY_POOL_LENGTH,
										 sizeof(uint8_t *));

	/* Check the queue was created successfully. */
	configASSERT(NULL != h_queue_i2c_memory_pool);

	/* Add queue to registry. */
	vQueueAddToRegistry(h_queue_i2c_memory_pool, "I2C Memory Pool");

	/* Initialize the static memory pool before any task can use the driver. */
	configASSERT(pdPASS == i2c_driver_memory_pool_init());

	/* Create queue used to send transfer requests to the I2C gatekeeper. */
	h_queue_i2c_driver = xQueueCreate(APP_QUEUE_I2C_DRIVER_LENGTH,
									 sizeof(i2c_driver_request_t));

	/* Check the queue was created successfully. */
	configASSERT(NULL != h_queue_i2c_driver);

	/* Add queue to registry. */
	vQueueAddToRegistry(h_queue_i2c_driver, "I2C Transactions");

	/* Add threads, ... */
	BaseType_t ret;

	/* I2C gatekeeper task thread at priority 3 */
	ret = xTaskCreate(task_i2c_gatekeeper,				/* Pointer to the function thats implement the task. */
					  "I2C Gatekeeper",					/* Text name for the task. This is to facilitate debugging only. */
					  APP_TASK_GATEKEEPER_STACK_SIZE,		/* Stack depth in words. */
					  NULL,									/* We are not using the task parameter. */
					  APP_TASK_GATEKEEPER_PRIORITY,		/* This task will run at priority 3. */
					  &h_task_i2c_gatekeeper);			/* We are using a variable as task handle. */

	/* Check the thread was created successfully. */
	configASSERT(pdPASS == ret);

	/* Display task thread at priority 2 */
	ret = xTaskCreate(task_display,						/* Pointer to the function thats implement the task. */
					  "Task Display",					/* Text name for the task. This is to facilitate debugging only. */
					  APP_TASK_DEVICE_STACK_SIZE,			/* Stack depth in words. */
					  NULL,								/* We are not using the task parameter. */
					  APP_TASK_DEVICE_PRIORITY,			/* This task will run at priority 2. */
					  &h_task_display);					/* We are using a variable as task handle. */

	/* Check the thread was created successfully. */
	configASSERT(pdPASS == ret);

	/* EEPROM task thread at priority 2 */
	ret = xTaskCreate(task_eeprom,						/* Pointer to the function thats implement the task. */
					  "Task EEPROM",					/* Text name for the task. This is to facilitate debugging only. */
					  APP_TASK_DEVICE_STACK_SIZE,			/* Stack depth in words. */
					  NULL,								/* We are not using the task parameter. */
					  APP_TASK_DEVICE_PRIORITY,			/* This task will run at priority 2. */
					  &h_task_eeprom);					/* We are using a variable as task handle. */

	/* Check the thread was created successfully. */
	configASSERT(pdPASS == ret);

	/* Test task thread at priority 1 */
	ret = xTaskCreate(task_test,						/* Pointer to the function thats implement the task. */
					  "Task Test",						/* Text name for the task. This is to facilitate debugging only. */
					  APP_TASK_TEST_STACK_SIZE,			/* Stack depth in words. */
					  NULL,								/* We are not using the task parameter. */
					  APP_TASK_TEST_PRIORITY,			/* This task will run at priority 1. */
					  &h_task_test);						/* We are using a variable as task handle. */

	/* Check the thread was created successfully. */
	configASSERT(pdPASS == ret);

	/* Update the number of application tasks created. */
	g_tasks_cnt = TASK_QTY;

	/* Total amount of heap space that remains unallocated. Is also available
	 * with xFreeBytesRemaining variable for heap management schemes 2 to 5.
	 * Memory array used by heap_4 is specified as:
	 * uint8_t ucHeap[configTOTAL_HEAP_SIZE]; */
	ret = xPortGetFreeHeapSize();

	/* There is no dedicated list for task in Running mode (as we have only
	 * one task in this state at the moment), but the currently run task ID
	 * is stored in variable pxCurrentTCB */

	/* Application Interrupts Init */
	app_it_init();

	/* Init Cycle Counter */
	cycle_counter_init();
}

/********************** end of file ******************************************/
