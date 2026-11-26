#include "usb_out.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "usbd_cdc_if.h"
#include "app_config.h"
#include "sense.h"
#include "protocol.h"
#include "command.h"

extern USBD_HandleTypeDef hUsbDeviceFS;

#define VALUES_CHARS (6 * TAXEL_COUNT + 2)                       /* "4095 " per taxel + "\r\n" */
#define DIAG_NUMBERS (SCAN_ROWS + 2 * SCAN_CHANNELS + SCAN_ROWS * SCAN_CHANNELS + SENSE_DAC_SCALES + 3)
#define DIAG_CHARS   (2 + 11 + 6 * DIAG_NUMBERS + 2)            /* "#d" + " <frame>" + " 16380" per number + "\r\n" */

/* "#c NAME=value ... BUILD=date_time": the app_config.h settings compiled into this image, once per second (~450 bytes/s,
   also with OUTPUT_DIAG 0), so the visualizer shows what is flashed, not what is in the file on disk.
   Other readers of the USB line skip lines that start with '#'. */
#define STR_(x) #x
#define STR(x)  STR_(x)
static const char cfg_line[] =
  "#c GLOVE_WIRING_CASE=" STR(GLOVE_WIRING_CASE) " OUTPUT_SENSITIVITY=" STR(OUTPUT_SENSITIVITY)
  " SENS_LEVEL_FULL=" STR(SENS_LEVEL_FULL) " SENS_LEVEL_MEDIUM=" STR(SENS_LEVEL_MEDIUM) " SENS_LEVEL_LIGHT=" STR(SENS_LEVEL_LIGHT)
  " PGA_GAIN=" STR(PGA_GAIN) " PGA_GAIN_LIGHT=" STR(PGA_GAIN_LIGHT) " SCAN_FRAMERATE=" STR(SCAN_FRAMERATE)
  " RANGING_ENABLE=" STR(RANGING_ENABLE) " RANGING_PER_ROW=" STR(RANGING_PER_ROW)
  " TARE_ENABLE=" STR(TARE_ENABLE) " TARE_PER_TAXEL=" STR(TARE_PER_TAXEL) " TARE_QUIET_LEVEL=" STR(TARE_QUIET_LEVEL)
  " TARE_STABLE_BAND=" STR(TARE_STABLE_BAND) " TARE_STABLE_BAND_LIGHT=" STR(TARE_STABLE_BAND_LIGHT) " TARE_QUIET_MS=" STR(TARE_QUIET_MS) " TARE_HARD_LEVEL=" STR(TARE_HARD_LEVEL)
  " TARE_COOLDOWN_MS=" STR(TARE_COOLDOWN_MS) " DEADBAND_ENABLE=" STR(DEADBAND_ENABLE) " DEADBAND_LEVELS=" STR(DEADBAND_SENS0) "/" STR(DEADBAND_SENS1)
  "/" STR(DEADBAND_SENS2) "/" STR(DEADBAND_SENS3) "/" STR(DEADBAND_SENS4)
  " CAL_SCALE_ENABLE=" STR(CAL_SCALE_ENABLE) " OUTPUT_DIAG=" STR(OUTPUT_DIAG) " SETTLE_TEST=" STR(SETTLE_TEST)
  " FILTER_ENABLE=" STR(FILTER_ENABLE) " FILTER_REJECT_8192=" STR(FILTER_REJECT_8192) " FILTER_NULL_AVG=" STR(FILTER_NULL_AVG)
  " FILTER_EURO=" STR(FILTER_EURO) " FILTER_EURO_MIN_HZ=" STR(FILTER_EURO_MIN_HZ) " FILTER_EURO_BETA=" STR(FILTER_EURO_BETA)
  " BUILD=" __DATE__ "_" __TIME__ "\r\n";                     /* the spaces in __DATE__ become '_' when sent */
#define CFG_CHARS (sizeof(cfg_line) - 1U)

static char cdc_tx_buf[VALUES_CHARS + (OUTPUT_DIAG ? DIAG_CHARS : 0) + CFG_CHARS + 1] = {0};
static uint32_t frame_count = 0;                                /* every frame, also the dropped ones */
static bool cfg_due = true;                                     /* send "#c" with the next line that goes out */

/* append the "#c" line; the spaces inside the BUILD date become '_', so every setting stays one word */
static bool append_cfg(size_t *idx)
{
  const size_t build_at = (size_t)(strstr(cfg_line, " BUILD=") - cfg_line) + 1U;
  if (sizeof(cdc_tx_buf) - *idx <= CFG_CHARS)
  {
    return false;
  }
  for (size_t i = 0; i < CFG_CHARS; i++)
  {
    cdc_tx_buf[*idx + i] = (i > build_at && cfg_line[i] == ' ') ? '_' : cfg_line[i];
  }
  *idx += CFG_CHARS;
  return true;
}

/* append one formatted number; false when it does not fit */
static bool put(size_t *idx, const char *fmt, unsigned v)
{
  int ret = snprintf(&cdc_tx_buf[*idx], sizeof(cdc_tx_buf) - *idx, fmt, v);
  if (ret < 0 || (size_t)ret >= sizeof(cdc_tx_buf) - *idx)
  {
    return false;
  }
  *idx += ret;
  return true;
}

/* "#d <frame> <scale row 0..8> <null TIA 0..3> <cal TIA 0..3> <raw row 0..8 x TIA 0..3> <drive 0..4> <sens> <gain> <filter>\r\n"
   sens: output sensitivity this frame was scanned at; gain: its PGA gain, 1024 = PGA_GAIN (light: measured);
   filter: filter chain on (1) or off (0). The host needs sens / gain to put light-mode raw readings in the same units. */
static bool append_diag(const scan_frame_t *f, size_t *idx)
{
  bool ok = put(idx, "#d %u", (unsigned)frame_count);
  for (uint8_t k = 0; k < SCAN_ROWS && ok; k++)
  {
    ok = put(idx, " %u", f->scale[k]);
  }
  for (uint8_t t = 0; t < SCAN_CHANNELS && ok; t++)
  {
    ok = put(idx, " %u", f->null[t]);
  }
  for (uint8_t t = 0; t < SCAN_CHANNELS && ok; t++)
  {
    ok = put(idx, " %u", f->cal[t]);
  }
  for (uint8_t k = 0; k < SCAN_ROWS && ok; k++)
  {
    for (uint8_t t = 0; t < SCAN_CHANNELS && ok; t++)
    {
      ok = put(idx, " %u", f->raw[k][t]);
    }
  }
  for (uint8_t s = 0; s < SENSE_DAC_SCALES && ok; s++)
  {
    ok = put(idx, " %u", sense_drive(s));
  }
  ok = ok && put(idx, " %u", f->sens) && put(idx, " %u", (unsigned)sense_gain(f->sens))
          && put(idx, " %u", command_filter() ? 1U : 0U);
  return ok && put(idx, "\r\n", 0U);
}

void output_sensor_data(const uint16_t sensor_values[TAXEL_COUNT], const scan_frame_t *f)
{
  if (OUTPUT_PROTOCOL == 1)
  {
    protocol_send(sensor_values);                              /* framed: no text lines */
    return;
  }
  frame_count++;
  if (frame_count % SCAN_FRAMERATE == 0U)
  {
    cfg_due = true;                                             /* once per second */
  }

  /* drop this frame while no host is connected or the previous line is still being sent:
     CDC_Transmit_FS does not copy cdc_tx_buf */
  if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED ||
      ((USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData)->TxState != 0U)
  {
    return;
  }

  size_t idx_char = 0;
  int ret;
  for (size_t i = 0; i < TAXEL_COUNT; i++)
  {
    /* "v0 v1 ... v28\r\n": a space between values, none after the last */
    ret = snprintf(&cdc_tx_buf[idx_char], sizeof(cdc_tx_buf) - idx_char, (i == 0) ? "%u" : " %u", sensor_values[i]);
    if (ret < 0 || (size_t)ret >= sizeof(cdc_tx_buf) - idx_char)
    {
      return;
    }
    idx_char += ret;
  }
  ret = snprintf(&cdc_tx_buf[idx_char], sizeof(cdc_tx_buf) - idx_char, "\r\n");
  if (ret < 0 || (size_t)ret >= sizeof(cdc_tx_buf) - idx_char)
  {
    return;
  }
  idx_char += ret;

  /* the #d line goes in the same transmit: a second CDC_Transmit_FS would find TxState busy */
  if (OUTPUT_DIAG && append_diag(f, &idx_char) == false)
  {
    return;
  }
  if (cfg_due && append_cfg(&idx_char))
  {
    cfg_due = false;
  }

  CDC_Transmit_FS((uint8_t *)cdc_tx_buf, (uint16_t)idx_char);
}
