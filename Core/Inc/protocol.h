#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include "mapping.h"

void protocol_receive(const uint8_t *buf, uint32_t len);   /* from command_receive (USB interrupt): Identify / Start / Stop frames */
void protocol_send(const uint16_t values[TAXEL_COUNT]);    /* main loop, every frame: Identity when asked, Data while streaming */

#endif /* PROTOCOL_H */
