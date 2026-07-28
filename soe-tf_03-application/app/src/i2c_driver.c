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

/********************** macros and definitions *******************************/
#define I2C_DRIVER_ADDRESS_MAX			0x7Fu
#define I2C_DRIVER_NOTIFY_CLEAR_ENTRY	0ul
#define I2C_DRIVER_NOTIFY_CLEAR_EXIT	UINT32_MAX

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
i2c_driver_status_t i2c_driver_transmit(uint8_t device_address,
										uint8_t *p_data,
										uint16_t length,
										uint32_t transfer_timeout,
										TickType_t queue_timeout)
{
	/* Declare & Initialize Function variables */
	BaseType_t result;
	uint32_t notification_value;
	i2c_driver_request_t request;

	/* Validate transmission parameters. */
	if ((NULL == h_queue_i2c_driver) ||
		(NULL == p_data) ||
		(0u == length) ||
		(0ul == transfer_timeout) ||
		(device_address > I2C_DRIVER_ADDRESS_MAX))
	{
		return I2C_DRIVER_STATUS_INVALID_ARGUMENT;
	}

	/* Prepare the request copied into the gatekeeper queue. */
	request.device_address = device_address;
	request.p_data = p_data;
	request.length = length;
	request.transfer_timeout = transfer_timeout;
	request.requester = xTaskGetCurrentTaskHandle();

	/* Reserve the calling task notification for the driver response. */
	(void)xTaskNotifyStateClear(NULL);

	/* Send the transmission request to the I2C gatekeeper task. */
	result = xQueueSendToBack(h_queue_i2c_driver, &request, queue_timeout);

	if (pdPASS != result)
	{
		return I2C_DRIVER_STATUS_QUEUE_ERROR;
	}

	/*
	 * Wait until the gatekeeper completes the interrupt transfer. The caller
	 * must remain blocked because the queued request only contains a pointer
	 * to the caller-owned data buffer.
	 */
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

/********************** internal functions definition ************************/

/********************** end of file ******************************************/
