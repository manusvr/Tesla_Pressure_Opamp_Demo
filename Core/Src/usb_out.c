#include "usb_out.h"

#include <stdbool.h>
#include <stdio.h>

#include "usbd_cdc_if.h"
#include "app_config.h"
#include "sense.h"

extern USBD_HandleTypeDef hUsbDeviceFS;

#define VALUES_CHARS (6 * TAXEL_COUNT + 2)                       /* "4095 " per taxel + "\r\n" */
#define DIAG_NUMBERS (SCAN_ROWS + 2 * SCAN_CHANNELS + SCAN_ROWS * SCAN_CHANNELS + SENSE_DAC_SCALES)
#define DIAG_CHARS   (2 + 11 + 6 * DIAG_NUMBERS + 2)            /* "#d" + " <frame>" + " 16380" per number + "\r\n" */

static char cdc_tx_buf[VALUES_CHARS + (OUTPUT_DIAG ? DIAG_CHARS : 0) + 1] = {0};
static uint32_t frame_count = 0;                                /* every frame, also the dropped ones */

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

/* "#d <frame> <scale row 0..8> <null TIA 0..3> <cal TIA 0..3> <raw row 0..8 x TIA 0..3> <drive 0..4>\r\n" */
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
  return ok && put(idx, "\r\n", 0U);
}

void output_sensor_data(const uint16_t sensor_values[TAXEL_COUNT], const scan_frame_t *f)
{
  frame_count++;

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

  CDC_Transmit_FS((uint8_t *)cdc_tx_buf, (uint16_t)idx_char);
}
