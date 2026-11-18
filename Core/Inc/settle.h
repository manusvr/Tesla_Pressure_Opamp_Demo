#ifndef SETTLE_H
#define SETTLE_H

#include <stdbool.h>
#include <stdint.h>
#include "scan.h"

void settle_request(const uint8_t *buf, uint32_t len);  /* from CDC_Receive_FS: "settle" or "settle real" */
bool settle_pending(void);
void settle_run(const uint8_t scale[SCAN_ROWS]);        /* main loop: stop the scan, capture, send "#t" lines, restart */

#endif /* SETTLE_H */
