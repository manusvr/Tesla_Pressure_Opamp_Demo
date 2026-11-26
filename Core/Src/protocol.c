#include "protocol.h"

#include <stdbool.h>
#include <stddef.h>

#include "stm32g4xx_hal.h"
#include "usbd_cdc_if.h"
#include "app_config.h"
#include "command.h"

/* Framed USB protocol for MANUS Core (PROTOCOL.md, RND-1454), used with OUTPUT_PROTOCOL 1.
 * Frame: A5 5A <type> <length> <payload> <CRC-8/MAXIM over type, length and payload>, integers little-endian.
 * Core sends Identify, Sensitivity, Start, Stop and Tare; the board answers Identify with Identity and streams Data after Start.
 * Tare and unknown types are ignored: the tare stays in Core. */

extern USBD_HandleTypeDef hUsbDeviceFS;

#define SYNC0            0xA5U
#define SYNC1            0x5AU
#define T_IDENTITY       0x01U
#define T_DATA           0x02U
#define T_IDENTIFY       0x10U
#define T_START          0x11U
#define T_STOP           0x12U
#define T_SENSITIVITY    0x14U

#define PROTOCOL_VERSION 1U
#define LAYOUT_ID        1U                                   /* Core's built-in layout of the Tesla proto board */
#define IDENTITY_LEN     9U
#define DATA_LEN         (8U + 2U * TAXEL_COUNT)              /* 66 bytes for 29 taxels */
#define FRAME_LEN(n)     (5U + (n))

static uint8_t tx_buf[FRAME_LEN(IDENTITY_LEN) + FRAME_LEN(DATA_LEN)];  /* CDC_Transmit_FS does not copy it */
static volatile bool identity_due = false;                    /* Identify received: answer with the next frame */
static volatile bool streaming = false;                       /* between Start and Stop */
static uint32_t sequence = 0;                                 /* Data frames sent */

static uint16_t rx_pos = 0;                                   /* bytes seen of the frame being read */
static uint8_t rx_type = 0;
static uint8_t rx_len = 0;
static uint8_t rx_crc = 0;
static uint8_t rx_first = 0;                                  /* first payload byte: Sensitivity's range */

/* CRC-8/MAXIM: polynomial 0x31 bit-reflected (0x8C), init 0, no final xor */
static uint8_t crc8_byte(uint8_t crc, uint8_t b)
{
  crc ^= b;
  for (uint8_t i = 0; i < 8U; i++)
  {
    crc = ((crc & 0x01U) != 0U) ? (uint8_t)((crc >> 1) ^ 0x8CU) : (uint8_t)(crc >> 1);
  }
  return crc;
}

static void handle_frame(uint8_t type)
{
  if (type == T_IDENTIFY)
  {
    identity_due = true;                                      /* also while streaming */
  }
  else if (type == T_START)
  {
    streaming = true;                                         /* rate ignored: always SCAN_FRAMERATE, Core caps what it forwards */
  }
  else if (type == T_STOP)
  {
    streaming = false;
  }
  else if (type == T_SENSITIVITY && rx_len >= 1U)
  {
    command_set_sensitivity(rx_first);                        /* the scan switches at the next frame boundary, as with "sens ..." */
  }
}

/* byte by byte, so a frame split over two USB packets or two frames in one packet both work */
void protocol_receive(const uint8_t *buf, uint32_t len)
{
  for (uint32_t i = 0; i < len; i++)
  {
    uint8_t b = buf[i];
    if (rx_pos == 0U)
    {
      rx_pos = (b == SYNC0) ? 1U : 0U;
    }
    else if (rx_pos == 1U)
    {
      rx_pos = (b == SYNC1) ? 2U : ((b == SYNC0) ? 1U : 0U);
    }
    else if (rx_pos == 2U)
    {
      rx_type = b;
      rx_crc = crc8_byte(0U, b);
      rx_pos = 3U;
    }
    else if (rx_pos == 3U)
    {
      rx_len = b;
      rx_crc = crc8_byte(rx_crc, b);
      rx_pos = 4U;
    }
    else if (rx_pos < 4U + rx_len)                            /* payload: only Sensitivity's first byte is used */
    {
      if (rx_pos == 4U)
      {
        rx_first = b;
      }
      rx_crc = crc8_byte(rx_crc, b);
      rx_pos++;
    }
    else                                                      /* the CRC byte */
    {
      if (b == rx_crc)
      {
        handle_frame(rx_type);
      }
      rx_pos = 0U;
    }
  }
}

static void put_u16(uint8_t *p, uint16_t v)
{
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

static void put_u32(uint8_t *p, uint32_t v)
{
  put_u16(&p[0], (uint16_t)v);
  put_u16(&p[2], (uint16_t)(v >> 16));
}

/* sync, type, length and CRC around a payload already at f[4..]; returns the frame length */
static size_t close_frame(uint8_t *f, uint8_t type, uint8_t len)
{
  uint8_t crc = 0U;
  f[0] = SYNC0;
  f[1] = SYNC1;
  f[2] = type;
  f[3] = len;
  for (size_t i = 2U; i < 4U + len; i++)
  {
    crc = crc8_byte(crc, f[i]);
  }
  f[4U + len] = crc;
  return FRAME_LEN(len);
}

void protocol_send(const uint16_t values[TAXEL_COUNT])
{
  if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED)
  {
    streaming = false;                                        /* unplugged: wait for Identify / Start again */
    identity_due = false;
    return;
  }
  if (((USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData)->TxState != 0U)
  {
    return;                                                   /* previous transmit still going out: drop this frame */
  }

  size_t n = 0U;
  if (identity_due)                                           /* Identity and Data in one transmit: a second one would find TxState busy */
  {
    identity_due = false;
    uint8_t *p = &tx_buf[n + 4U];
    p[0] = PROTOCOL_VERSION;
    put_u32(&p[1], HAL_GetUIDw0() ^ HAL_GetUIDw1() ^ HAL_GetUIDw2());   /* board serial from the chip's unique id */
    p[5] = GLOVE_SIDE;
    p[6] = TAXEL_COUNT;
    put_u16(&p[7], LAYOUT_ID);
    n += close_frame(&tx_buf[n], T_IDENTITY, IDENTITY_LEN);
  }
  if (streaming)
  {
    uint8_t *p = &tx_buf[n + 4U];
    sequence++;
    put_u32(&p[0], sequence);
    put_u32(&p[4], HAL_GetTick() * 1000U);                    /* board clock in us (ms steps), informational in Core */
    for (size_t i = 0; i < TAXEL_COUNT; i++)
    {
      put_u16(&p[8U + 2U * i], values[i]);
    }
    n += close_frame(&tx_buf[n], T_DATA, DATA_LEN);
  }
  if (n > 0U)
  {
    CDC_Transmit_FS(tx_buf, (uint16_t)n);
  }
}
