#include "settle.h"

#include <stdio.h>
#include <string.h>

#include "main.h"
#include "usbd_cdc_if.h"
#include "app_config.h"
#include "mux.h"
#include "sense.h"

extern USBD_HandleTypeDef hUsbDeviceFS;

/* states = the scan's steps: 0..8 row k, 9 null, 10 CAL */
#define ST_NULL   SCAN_ROWS
#define ST_CAL    (SCAN_ROWS + 1U)
#define S_MAX     (SENSE_DAC_SCALES - 1U)  /* scale 4: most drive */
#define HOLD_US   2000U                     /* "from" state held this long: fully settled (74 tau) */
#define REPEATS   3U                        /* readings per delay, sent as their sum */
#define REF_US    3000U                     /* reference: same "to" state, settled; taken right after every reading */

static const uint16_t delay_us[] = { 0, 20, 40, 60, 80, 100, 120, 140, 160, 180, 200, 230, 260, 300,
                                     350, 400, 450, 500, 600, 700, 800, 1000, 3000 };  /* each <= REF_US */
#define N_DELAYS (sizeof(delay_us) / sizeof(delay_us[0]))

static volatile uint8_t request;           /* 0: none, 1: "settle" (all), 2: "settle real" (scan order only) */
static char line[96];                      /* CDC_Transmit_FS does not copy: refilled only after TxState is free */

void settle_request(const uint8_t *buf, uint32_t len)
{
    if (SETTLE_TEST == 0 || len < 6U || memcmp(buf, "settle", 6) != 0)
    {
        return;
    }
    request = (len >= 11U && memcmp(&buf[7], "real", 4) == 0) ? 2U : 1U;
}

bool settle_pending(void)
{
    return request != 0U;
}

static void wait_us(uint32_t us)           /* DWT cycle counter: works with interrupts off */
{
    uint32_t start = DWT->CYCCNT, cycles = us * (SystemCoreClock / 1000000U);
    while (DWT->CYCCNT - start < cycles)
    {
    }
}

static void select_state(uint8_t st, uint8_t scale)   /* as select_step() in scan.c: DAC, then the mux */
{
    sense_set_scale(scale);
    if (st < SCAN_ROWS)
    {
        select_row(st);
    }
    else if (st == ST_NULL)
    {
        select_null_ref();
    }
    else
    {
        select_cal_a();
    }
}

static bool tx_free(void)                  /* previous line sent; false after 100 ms (host stopped reading) */
{
    uint32_t t0 = HAL_GetTick();
    while (((USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData)->TxState != 0U)
    {
        if (HAL_GetTick() - t0 > 100U)
        {
            return false;
        }
    }
    return true;
}

static bool send(int n)
{
    return n > 0 && (size_t)n < sizeof(line) && CDC_Transmit_FS((uint8_t *)line, (uint16_t)n) == USBD_OK;
}

/* one switch from -> to; per delay: "#t <group> <from> <scale> <to> <scale> <delay_us> <sum TIA 0..3>",
 * sum = reading(delay) - reading(REF_US) over REPEATS: the paired reference cancels slow drift of the pad */
static bool capture(uint8_t group, uint8_t from, uint8_t s_from, uint8_t to, uint8_t s_to)
{
    for (uint8_t i = 0; i < N_DELAYS; i++)
    {
        int32_t sum[SCAN_CHANNELS] = {0};
        for (uint8_t r = 0; r < REPEATS; r++)
        {
            uint16_t v[SCAN_CHANNELS], ref[SCAN_CHANNELS];
            select_state(from, s_from);
            wait_us(HOLD_US);
            __disable_irq();               /* no USB interrupt between the switch and the readings (max ~3.8 ms) */
            select_state(to, s_to);
            wait_us(delay_us[i]);
            sense_read4(v);                /* reading at the delay */
            wait_us(REF_US - delay_us[i]); /* same "to" state: the reference always starts REF_US + one reading after the switch */
            sense_read4(ref);
            __enable_irq();
            for (uint8_t t = 0; t < SCAN_CHANNELS; t++)
            {
                sum[t] += (int32_t)v[t] - (int32_t)ref[t];
            }
        }
        if (tx_free() == false ||
            send(snprintf(line, sizeof(line), "#t %u %u %u %u %u %u %ld %ld %ld %ld\r\n",
                          group, from, s_from, to, s_to, delay_us[i],
                          (long)sum[0], (long)sum[1], (long)sum[2], (long)sum[3])) == false)
        {
            return false;
        }
    }
    return true;
}

void settle_run(const uint8_t scale[SCAN_ROWS])
{
    uint8_t mode = request;
    request = 0U;
    if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED)
    {
        return;
    }
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;     /* DWT cycle counter for wait_us() */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    scan_stop();
    uint8_t s8 = scale[SCAN_ROWS - 1U];                 /* null and CAL run at row 8's scale, as in the scan */
    bool ok = tx_free() && send(snprintf(line, sizeof(line), "#t hdr %u %u diff\r\n", scan_read_delay_us(), REPEATS));   /* diff: values are reading - reference */

    if (mode == 1U)                                     /* group 0: CAL, needs no glove */
    {
        ok = ok && capture(0, ST_NULL, 0, ST_CAL, 0);
        ok = ok && capture(0, ST_NULL, S_MAX, ST_CAL, S_MAX);
        ok = ok && capture(0, ST_CAL, S_MAX, ST_NULL, S_MAX);
    }
    for (uint8_t k = 1; k < SCAN_ROWS; k++)             /* group 1: the scan's own order, at the scales in use */
    {
        ok = ok && capture(1, k - 1U, scale[k - 1U], k, scale[k]);
    }
    ok = ok && capture(1, SCAN_ROWS - 1U, s8, ST_NULL, s8);
    ok = ok && capture(1, ST_NULL, s8, ST_CAL, s8);
    ok = ok && capture(1, ST_CAL, s8, 0, scale[0]);
    if (mode == 1U)                                     /* group 2: largest step onto every row line */
    {
        for (uint8_t k = 0; k < SCAN_ROWS; k++)
        {
            ok = ok && capture(2, ST_CAL, S_MAX, k, S_MAX);
        }
    }
    if (ok)
    {
        (void)(tx_free() && send(snprintf(line, sizeof(line), "#t end\r\n")));
    }
    scan_start();
}
