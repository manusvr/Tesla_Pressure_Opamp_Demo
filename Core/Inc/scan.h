#ifndef SCAN_H
#define SCAN_H

#include <stdbool.h>
#include <stdint.h>
#include "app_config.h"

#define  SCAN_ROWS      9
#define SCAN_CHANNELS  4                /* TIA 0..3 */
#define SCAN_STEPS     (SCAN_ROWS + 2)  /* Rows + null step + CAll */

typedef struct
{
    uint16_t raw[SCAN_ROWS][SCAN_CHANNELS];
    uint16_t null[SCAN_CHANNELS];   /* null reference, same path, no row driven */
    uint16_t cal[SCAN_CHANNELS];    /* CAL_A, 9.09 kOhm on every column */
    uint8_t  scale[SCAN_ROWS];      /* DAC scale per row of this frame, 0..4 (all equal unless RANGING_PER_ROW) */
    uint8_t  sens;                  /* output sensitivity this frame was scanned at; SENS_LEVEL_LIGHT = PGA_GAIN_LIGHT */
} scan_frame_t;

void scan_start(void);              /* starts TIM6 Triggers frame steps */
void scan_stop(void);               /* pause; scan_start() restarts with a fresh frame */
uint16_t scan_read_delay_us(void);  /* time from a step's switch to its reading, us */
bool scan_frame_ready(void);
void scan_take(scan_frame_t *out);  /* copy the last finished frame */

#endif /* SCAN_H */
