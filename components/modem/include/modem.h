#ifndef MODEM_H
#define MODEM_H
#include <stddef.h>

void modem_task(void *p1, void *p2, void *p3);

/**
 * @brief Init the 4G Modem by initializing the UART communication
 *
 * @return 0 on success, negative error code otherwise.
 */

int modem_init(void);

void modem_send_at(const char *command);

int modem_read_response(char *response, size_t size);


void modem_sim_state(void);
#endif
