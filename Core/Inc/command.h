#ifndef COMMAND_H
#define COMMAND_H

#include <stdint.h>
#include <stdbool.h>

void command_receive(const uint8_t *buf, uint32_t len);  /* from CDC_Receive_FS: "settle ...", "sens full|medium|light", "filter on|off" */
uint8_t command_sensitivity(void);                        /* output sensitivity in use, 0..4 */
void command_set_sensitivity(uint8_t range);              /* Sensitivity frame (0x14): 0 full, 1 medium, 2 light; other values ignored */
bool command_filter(void);                                /* filter chain in use (FILTER_ENABLE at start-up) */

#endif /* COMMAND_H */
