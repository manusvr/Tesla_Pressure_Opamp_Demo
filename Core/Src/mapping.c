#include <stdbool.h>
#include "mapping.h"
#include "sense.h"
#include "ranging.h"
#include "tare.h"
#include "command.h"

_Static_assert(DEADBAND_SENS0 < TARE_QUIET_LEVEL && DEADBAND_SENS1 < TARE_QUIET_LEVEL && DEADBAND_SENS2 < TARE_QUIET_LEVEL &&
               DEADBAND_SENS3 < TARE_QUIET_LEVEL && DEADBAND_SENS4 < TARE_QUIET_LEVEL, "every DEADBAND_SENSx must be below TARE_QUIET_LEVEL");

/* deadband per output sensitivity 0..4 (app_config.h) */
static const uint8_t deadband[SENSE_DAC_SCALES] = { DEADBAND_SENS0, DEADBAND_SENS1, DEADBAND_SENS2, DEADBAND_SENS3, DEADBAND_SENS4 };

typedef struct
{
    uint8_t row;                    /* row k 0..8 */
    uint8_t tia;                    /* TIA t 0..3 */
} taxel_cell_t;

_Static_assert(GLOVE_WIRING_CASE >= 1 && GLOVE_WIRING_CASE <= 4, "GLOVE_WIRING_CASE must be 1, 2, 3 or 4");

/* Taxel to row and TIA mapping, per glove wiring case. The taxel order (0 = A1 ... 28 = H8)
   is the same in every case; only the cell each taxel is read from changes. */
static const taxel_cell_t taxel_cell[TAXEL_COUNT] =
{
#if GLOVE_WIRING_CASE == 1   /* ROW_0..8 = A..I, column pins 0..8 = 1..9 */
    [0]  = { 0, 0 },                /* A1 */
    [1]  = { 1, 0 },                /* B1 */
    [2]  = { 0, 1 },                /* A2 */
    [3]  = { 1, 1 },                /* B2 */
    [4]  = { 0, 2 },                /* A3 */
    [5]  = { 2, 1 },                /* C2 */
    [6]  = { 2, 0 },                /* C5 */
    [7]  = { 3, 0 },                /* D5 */
    [8]  = { 2, 2 },                /* C3 */
    [9]  = { 3, 2 },                /* D3 */
    [10] = { 3, 3 },                /* D4 */
    [11] = { 2, 3 },                /* C4 */
    [12] = { 1, 3 },                /* B4 */
    [13] = { 1, 2 },                /* B3 */
    [14] = { 4, 1 },                /* E6 */
    [15] = { 4, 0 },                /* E5 */
    [16] = { 5, 1 },                /* F6 */
    [17] = { 5, 0 },                /* F5 */
    [18] = { 4, 3 },                /* E4 */
    [19] = { 7, 2 },                /* H7 */
    [20] = { 7, 1 },                /* H6 */
    [21] = { 6, 2 },                /* G7 */
    [22] = { 6, 1 },                /* G6 */
    [23] = { 6, 3 },                /* G8 */
    [24] = { 8, 2 },                /* I7 */
    [25] = { 8, 0 },                /* I9 */
    [26] = { 7, 0 },                /* H9 */
    [27] = { 8, 3 },                /* I8 */
    [28] = { 7, 3 },                /* H8 */
#elif GLOVE_WIRING_CASE == 2   /* ROW_0..8 = I..A, column pins 0..8 = 9..1 */
    [0]  = { 8, 0 },                /* A1 */
    [1]  = { 7, 0 },                /* B1 */
    [2]  = { 8, 3 },                /* A2 */
    [3]  = { 7, 3 },                /* B2 */
    [4]  = { 8, 2 },                /* A3 */
    [5]  = { 6, 3 },                /* C2 */
    [6]  = { 6, 0 },                /* C5 */
    [7]  = { 5, 0 },                /* D5 */
    [8]  = { 6, 2 },                /* C3 */
    [9]  = { 5, 2 },                /* D3 */
    [10] = { 5, 1 },                /* D4 */
    [11] = { 6, 1 },                /* C4 */
    [12] = { 7, 1 },                /* B4 */
    [13] = { 7, 2 },                /* B3 */
    [14] = { 4, 3 },                /* E6 */
    [15] = { 4, 0 },                /* E5 */
    [16] = { 3, 3 },                /* F6 */
    [17] = { 3, 0 },                /* F5 */
    [18] = { 4, 1 },                /* E4 */
    [19] = { 1, 2 },                /* H7 */
    [20] = { 1, 3 },                /* H6 */
    [21] = { 2, 2 },                /* G7 */
    [22] = { 2, 3 },                /* G6 */
    [23] = { 2, 1 },                /* G8 */
    [24] = { 0, 2 },                /* I7 */
    [25] = { 0, 0 },                /* I9 */
    [26] = { 1, 0 },                /* H9 */
    [27] = { 0, 1 },                /* I8 */
    [28] = { 1, 1 },                /* H8 */
#elif GLOVE_WIRING_CASE == 3   /* ROW_0..8 = 1..9, column pins 0..8 = A..I */
    [0]  = { 0, 0 },                /* A1 */
    [1]  = { 0, 1 },                /* B1 */
    [2]  = { 1, 0 },                /* A2 */
    [3]  = { 1, 1 },                /* B2 */
    [4]  = { 2, 0 },                /* A3 */
    [5]  = { 1, 2 },                /* C2 */
    [6]  = { 4, 2 },                /* C5 */
    [7]  = { 4, 3 },                /* D5 */
    [8]  = { 2, 2 },                /* C3 */
    [9]  = { 2, 3 },                /* D3 */
    [10] = { 3, 3 },                /* D4 */
    [11] = { 3, 2 },                /* C4 */
    [12] = { 3, 1 },                /* B4 */
    [13] = { 2, 1 },                /* B3 */
    [14] = { 5, 0 },                /* E6 */
    [15] = { 4, 0 },                /* E5 */
    [16] = { 5, 1 },                /* F6 */
    [17] = { 4, 1 },                /* F5 */
    [18] = { 3, 0 },                /* E4 */
    [19] = { 6, 3 },                /* H7 */
    [20] = { 5, 3 },                /* H6 */
    [21] = { 6, 2 },                /* G7 */
    [22] = { 5, 2 },                /* G6 */
    [23] = { 7, 2 },                /* G8 */
    [24] = { 6, 0 },                /* I7 */
    [25] = { 8, 0 },                /* I9 */
    [26] = { 8, 3 },                /* H9 */
    [27] = { 7, 0 },                /* I8 */
    [28] = { 7, 3 },                /* H8 */
#elif GLOVE_WIRING_CASE == 4   /* ROW_0..8 = 9..1, column pins 0..8 = I..A */
    [0]  = { 8, 0 },                /* A1 */
    [1]  = { 8, 3 },                /* B1 */
    [2]  = { 7, 0 },                /* A2 */
    [3]  = { 7, 3 },                /* B2 */
    [4]  = { 6, 0 },                /* A3 */
    [5]  = { 7, 2 },                /* C2 */
    [6]  = { 4, 2 },                /* C5 */
    [7]  = { 4, 1 },                /* D5 */
    [8]  = { 6, 2 },                /* C3 */
    [9]  = { 6, 1 },                /* D3 */
    [10] = { 5, 1 },                /* D4 */
    [11] = { 5, 2 },                /* C4 */
    [12] = { 5, 3 },                /* B4 */
    [13] = { 6, 3 },                /* B3 */
    [14] = { 3, 0 },                /* E6 */
    [15] = { 4, 0 },                /* E5 */
    [16] = { 3, 3 },                /* F6 */
    [17] = { 4, 3 },                /* F5 */
    [18] = { 5, 0 },                /* E4 */
    [19] = { 2, 1 },                /* H7 */
    [20] = { 3, 1 },                /* H6 */
    [21] = { 2, 2 },                /* G7 */
    [22] = { 3, 2 },                /* G6 */
    [23] = { 1, 2 },                /* G8 */
    [24] = { 2, 0 },                /* I7 */
    [25] = { 0, 0 },                /* I9 */
    [26] = { 0, 1 },                /* H9 */
    [27] = { 1, 0 },                /* I8 */
    [28] = { 1, 1 },                /* H8 */
#endif
};

/* ---- filter chain (app_config.h FILTER_*), before the tare ---- */
#define PGA_BIAS_READING  8192U          /* exactly this = the PGA input open (TIA 2 fault, 19 Nov): not a real reading */
#define TWO_PI_F          6.2831853f
#define NULL_AVG          FILTER_NULL_AVG                   /* always built: the host can switch the filter on */
#define EURO_R(fc)        (TWO_PI_F * (fc) / (float)SCAN_FRAMERATE)
#define EURO_ALPHA(fc)    (EURO_R(fc) / (EURO_R(fc) + 1.0f))

_Static_assert(FILTER_NULL_AVG >= 1 && FILTER_NULL_AVG <= 64, "FILTER_NULL_AVG must be 1..64");

static uint16_t keep_null[SCAN_CHANNELS];                 /* last reading per channel that was not 8192 */
static uint16_t keep_raw[SCAN_ROWS][SCAN_CHANNELS];
static bool     keep_valid = false;

static uint16_t null_hist[NULL_AVG][SCAN_CHANNELS];      /* the last NULL_AVG nulls per TIA */
static uint32_t null_sum[SCAN_CHANNELS];
static uint8_t  null_n = 0;                               /* nulls in the sum, 1..NULL_AVG */
static uint8_t  null_pos = 0;

static float    euro_x[TAXEL_COUNT];                      /* filtered value, output counts */
static float    euro_dx[TAXEL_COUNT];                     /* filtered speed, output counts/s */
static bool     euro_valid = false;

static uint16_t reject_8192(uint16_t reading, uint16_t *keep)
{
    if (reading == PGA_BIAS_READING && keep_valid)
    {
        return *keep;                                     /* stuck at the PGA bias: keep the last real reading */
    }
    *keep = reading;
    return reading;
}

static void null_average_push(const uint16_t null[SCAN_CHANNELS], bool restart)
{
    if (restart)                                          /* other PGA gain = other null: start a new average */
    {
        null_n = 0;
        null_pos = 0;
        for (uint8_t t = 0; t < SCAN_CHANNELS; t++)
        {
            null_sum[t] = 0;
        }
    }
    for (uint8_t t = 0; t < SCAN_CHANNELS; t++)
    {
        if (null_n == NULL_AVG)                           /* full: drop the oldest */
        {
            null_sum[t] -= null_hist[null_pos][t];
        }
        null_hist[null_pos][t] = null[t];
        null_sum[t] += null[t];
    }
    null_pos = (uint8_t)((null_pos + 1U) % NULL_AVG);
    if (null_n < NULL_AVG)
    {
        null_n++;
    }
}

static uint32_t euro_filter(uint8_t i, uint32_t value, bool restart)
{
    float x = (float)value;
    if (restart)                                          /* start-up or level change: start at the new value, no jump */
    {
        euro_x[i] = x;
        euro_dx[i] = 0.0f;
        return value;
    }
    float dx = (x - euro_x[i]) * (float)SCAN_FRAMERATE;
    euro_dx[i] += EURO_ALPHA((float)FILTER_EURO_DCUT_HZ) * (dx - euro_dx[i]);
    float speed = (euro_dx[i] < 0.0f) ? -euro_dx[i] : euro_dx[i];
    float fc = (float)FILTER_EURO_MIN_HZ + (float)FILTER_EURO_BETA * speed;
    euro_x[i] += EURO_ALPHA(fc) * (x - euro_x[i]);
    return (uint32_t)(euro_x[i] + 0.5f);
}

void mapping_frame_to_taxels(const scan_frame_t *f, uint16_t out[TAXEL_COUNT])
{
    uint32_t value[TAXEL_COUNT];
    uint16_t null[SCAN_CHANNELS];
    uint16_t raw[SCAN_ROWS][SCAN_CHANNELS];
    static uint8_t last_sens = OUTPUT_SENSITIVITY;
    uint8_t sens = f->sens;                                      /* the level (and PGA gain) this frame was scanned at */
    bool level_changed = (sens != last_sens);
    static bool last_filt = (FILTER_ENABLE != 0);
    bool filt = command_filter();                                /* "filter on|off" from the host, FILTER_ENABLE at start-up */
    bool filt_changed = (filt != last_filt);
    last_filt = filt;
    if (filt_changed)
    {
        keep_valid = false;                                      /* no stale "previous reading" from before it was off */
    }

    if (TARE_ENABLE && level_changed)                           /* zero points to the new level and gain: no jump */
    {
        tare_rescale((uint32_t)sense_drive(sens) * sense_gain(sens), (uint32_t)sense_drive(last_sens) * sense_gain(last_sens));
    }
    last_sens = sens;

    /* filter 1: a reading of exactly 8192 keeps the previous one */
    for (uint8_t t = 0; t < SCAN_CHANNELS; t++)
    {
        null[t] = (filt && FILTER_REJECT_8192) ? reject_8192(f->null[t], &keep_null[t]) : f->null[t];
        for (uint8_t k = 0; k < SCAN_ROWS; k++)
        {
            raw[k][t] = (filt && FILTER_REJECT_8192) ? reject_8192(f->raw[k][t], &keep_raw[k][t]) : f->raw[k][t];
        }
    }
    keep_valid = true;

    /* filter 2: null averaged over the last n frames (filter off: this frame's null alone, as before) */
    uint8_t  n = 1;
    uint32_t nsum[SCAN_CHANNELS];
    for (uint8_t t = 0; t < SCAN_CHANNELS; t++)
    {
        nsum[t] = null[t];
    }
    if (filt)
    {
        null_average_push(null, level_changed || filt_changed);  /* switched on: start a new average */
        n = null_n;
        for (uint8_t t = 0; t < SCAN_CHANNELS; t++)
        {
            nsum[t] = null_sum[t];
        }
    }

    for (uint8_t i = 0; i < TAXEL_COUNT; i++)
    {
        uint32_t drive = sense_drive(f->scale[taxel_cell[i].row]);   /* DAC scale of this taxel's row */
        uint32_t ns    = nsum[taxel_cell[i].tia];
        uint32_t rsum  = (uint32_t)raw[taxel_cell[i].row][taxel_cell[i].tia] * n;

        /* pressed pad pulls raw below null; in 1/n ADC counts so the averaged null keeps its fraction,
           converted to the sensitivity's units so every scale gives the same value */
        uint32_t step = (rsum < ns) ? (uint32_t)((uint64_t)(ns - rsum) * sense_drive(sens) / ((uint64_t)drive * n)) : 0;
        value[i] = step * 4095U / SENSE_STEP_FULL;                /* largest trusted step = 4095 */

        if (filt && FILTER_EURO)                                  /* filter 3: adaptive low-pass per taxel */
        {
            value[i] = euro_filter(i, value[i], level_changed || filt_changed || euro_valid == false);
        }
    }
    euro_valid = true;

    if (TARE_ENABLE)                                              /* before the cap, so a tared pad still reaches 4095 */
    {
        tare_apply(value, (sens == SENS_LEVEL_LIGHT) ? TARE_STABLE_BAND_LIGHT : TARE_STABLE_BAND);
    }

    for (uint8_t i = 0; i < TAXEL_COUNT; i++)
    {
        if (DEADBAND_ENABLE && value[i] <= deadband[sens])        /* noise at rest: send 0; sens = the level of this frame */
        {
            value[i] = 0;
        }
        out[i] = (value[i] > 4095U) ? 4095U : value[i];
    }
}
