#ifndef COMMAND_H
#define COMMAND_H

#include <stdint.h>

void command_receive(const uint8_t *buf, uint32_t len);  /* from CDC_Receive_FS: "settle ...", "sens full|medium|light" */
uint8_t command_sensitivity(void);                        /* output sensitivity in use, 0..4 */

#endif /* COMMAND_H */
