#include "modem.h"
#include "zephyr/sys/util_macro.h"
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

#define MODEM_UART_NODE DT_NODELABEL(uart1)

static const struct device *modem_uart = DEVICE_DT_GET(MODEM_UART_NODE);

LOG_MODULE_REGISTER(MODEM);

// Modem init function
int modem_init(void)
{
    // Private variable declaration
    int ret;

    //Verify the UART device initialized
    if (!device_is_ready(modem_uart))
	{
	    // UART failed
        LOG_INF("UART device %s is not ready\n", modem_uart->name);
    }
    else
	{
	    // UART ready
        LOG_INF("UART device %s is ready\n", modem_uart->name);
    }

    // UART config
    const struct uart_config uart_cfg = {
        .baudrate = 115200,
        .parity = UART_CFG_PARITY_NONE,
        .stop_bits = UART_CFG_STOP_BITS_1,
        .data_bits = UART_CFG_DATA_BITS_8,
        .flow_ctrl = UART_CFG_FLOW_CTRL_NONE,
    };

    // Set the UART config and check if it's successfully set
    ret = uart_configure(modem_uart, &uart_cfg);

    //Check is the config is set
    if (ret != 0)
	{
        // Config not set
        LOG_ERR("Failed to configure UART (err: %d)\n", ret);
    }
    else
	{
	    // UART ready
        LOG_INF("UART successfully configure");
    }
    return ret;
}

void modem_send_at(const char *command)
{
    // Loop on the command to sens
    for (int i = 0; command[i] != '\0'; i++)
	{
        // Send character on UART
        uart_poll_out(modem_uart, command[i]);
    }

    // Send carriage return
    uart_poll_out(modem_uart, '\r');
}

int modem_read_response(char *response, size_t size)
{
    // Private variable(s) declaration
    unsigned char c;
    int ret;
    int i = 0;
    int timeout = 0;

    // Loop on respond table and timeout
    while (i < size - 1 && timeout < 200)
	{
	    // Get the uart data
        ret = uart_poll_in(modem_uart, &c);

        // Data receive
        if (ret == 0)
        {
            // Fill the table
            response[i] = c;

            // Increment the table
            i++;
            timeout = 0;
        }
        else
        {
            // Increase the timeout if no characters receive
            k_msleep(10);
            timeout++;
        }
    }

    // End the character chain
    response[i] = '\0';

    // Return number of characters received
    return i;
}

static void modem_flush(void)
{
	// Private variable declaration
    unsigned char c;

    // Read uart until it's empty
    while (uart_poll_in(modem_uart, &c) == 0)
    {
        // Do nothing
    }
}

static int modem_cmd_ok(const char *command, char *response, size_t size)
{
    // Private variable(s) declaration
    int len;
    int ret;


    // Empty the UART
    modem_flush();

    // Send the command
    modem_send_at(command);
    k_msleep(200);

    // Read the response
    len = modem_read_response(response, size);


    // No data received
    if (len <= 0)
    {
        ret = -ETIMEDOUT;
    }

    // If error is received then command failed
    else if (strstr(response, "ERROR") != NULL)
    {
        ret = -EIO;
    }

    // If OK received then commmand successfully worked
    else if (strstr(response, "OK") != NULL)
    {
        ret = 0;
    }

    // If the response is unknown
    else
	{
        ret  = -EIO;

    }

    return ret;
}


void modem_sim_state(void)
{
    // Private(s) variables declaration
	char response[128] = {0};
	int len = 0 ;

	// Send the command to see if the sim is there
    modem_send_at("AT+CPIN?");
    k_msleep(200);

    // Get the repsonse
    len = modem_read_response(response, sizeof(response));

    // If a message is received
    if (len > 0)
	{
        // Check if the sim is insert
        if (strstr(response, "+CME ERROR: 10") != NULL)
        {
            // Print error
            LOG_ERR("SIM non-insérée");
	    }

	    // Check if the sim is insert
        else if (strstr(response, "+CPIN: READY") != NULL)
        {
            //Print error
            LOG_INF("SIM prete aucun code PIN demandé");
        }

        // Check if the sim require a code pin
        else if (strstr(response, "+CPIN: SIM PIN") != NULL)
        {
            // Print error
            LOG_WRN("SIM prete mais code PIN demandé");
        }
        LOG_INF("Reponse modem: %s", response);
	}
    else
    {
        // Print error
        LOG_ERR("No message received");
    }
}


void modem_sim_network(void)
{
    // Private(s) variables declaration
	char response[128] = {0};
	int len = 0 ;

	// Send the command to see if the sim is there
    modem_send_at("AT+COPS?");
    k_msleep(200);

    // Get the repsonse
    len = modem_read_response(response, sizeof(response));

    // If a message is received
    if (len > 0)
	{
         LOG_INF("Reponse modem: %s", response);
	}
    else
    {
        // Print error
        LOG_ERR("No message received");
    }
}


// task cauldron just to check if modem 4G function work
void modem_task(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);
    modem_init();
    k_sleep(K_SECONDS(1));

    while (1)
	{
        modem_sim_network();
        k_sleep(K_SECONDS(5));
    }
}
