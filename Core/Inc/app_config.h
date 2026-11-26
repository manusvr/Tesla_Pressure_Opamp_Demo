#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Settings to tune. Hardware facts stay in their own module. */

#define SCAN_FRAMERATE      120     /* Hz */

#define RANGING_ENABLE    1       /* 1: DAC ranging, 0: fixed DAC at OUTPUT_SENSITIVITY */
#define RANGING_PER_ROW   1       /* 1: every row ranges on its own (a hard press only lowers its own row), 0: one DAC scale for the whole frame */

/* Output sensitivity 0..4 at start-up: higher = a lighter press reaches 4095.
 * Works in both modes; with ranging off it also sets the DAC.
 * The host can switch it while running: "sens full", "sens medium" or "sens light".
 *
 *   sensitivity | DAC code | DAC voltage
 *   ------------+----------+------------
 *        0      |   1911   |   1.540 V
 *        1      |   1737   |   1.399 V
 *        2      |   1365   |   1.100 V
 *        3      |    558   |   0.450 V
 *        4      |    252   |   0.203 V
 */
#define OUTPUT_SENSITIVITY  0       /* start-up: full (PGA_GAIN); light only after "sens light" from the host */
#define SENS_LEVEL_FULL     0       /* "sens full":   full range, a 60 N press stays below 4095 */
#define SENS_LEVEL_MEDIUM   2       /* "sens medium": ~20 N reaches 4095 */
#define SENS_LEVEL_LIGHT    4       /* "sens light":  most sensitive, ~5-10 N reaches 4095 */

/* Tare: zero point per taxel, set at start-up and when the hand is at rest.
 * At rest = below TARE_QUIET_LEVEL and not moving more than TARE_STABLE_BAND, for TARE_QUIET_MS. */
#define TARE_ENABLE        0      /* 1: on, 0: raw values */
#define TARE_PER_TAXEL      1       /* 1: each taxel re-tares on its own, 0: only when all taxels are at rest */
#define TARE_QUIET_LEVEL    22     /* output counts: below this a taxel counts as untouched */
#define TARE_STABLE_BAND    1      /* output counts, full and medium: a taxel that moves more than this is not at rest (rest noise ~ +-3, a finger hold moves more) */
#define TARE_STABLE_BAND_LIGHT 4   /* the same for "sens light": more rest noise in output counts at PGA_GAIN_LIGHT (18 Nov sweep) */
#define TARE_QUIET_MS       1000   /* at rest this long: re-tare */ 
#define TARE_HARD_LEVEL     1000    /* output counts: a press this hard starts the cooldown */
#define TARE_COOLDOWN_MS    2000    /* no re-tare this long after a hard press */
 
/* Deadband: values at or below this are sent as 0, hides noise at rest.
 * One value per output sensitivity 0..4, used for the level the board runs at: OUTPUT_SENSITIVITY at start-up,
 * then "sens full" = 0, "sens medium" = 2, "sens light" = 4. In output counts at that level; rest noise in output counts
 * grows with the sensitivity, so light needs the most. Light 10 from the 18 Nov sweep (PGA 7, TARE_STABLE_BAND 4),
 * the others scaled by the drive. Keep each below TARE_QUIET_LEVEL; check with the noise test (A8). */
#define DEADBAND_ENABLE     0      /* 1: on, 0: off */
#define DEADBAND_SENS0      1      /* "sens full" */
#define DEADBAND_SENS1      2
#define DEADBAND_SENS2      4      /* "sens medium" */
#define DEADBAND_SENS3      8
#define DEADBAND_SENS4      10     /* "sens light" */

/* Filter chain (19 Nov ladder sweep, tools/results/2026-11-19_ladder): runs before the tare and the deadband, at every level.
 * Light mode, untouched pads: deadband needed 26 -> ~2 output counts; a pressed pad's twitch ~10x lower.
 * Delay: a 300-count press reaches 90 % after ~17 ms, a 30-count touch after ~58 ms.
 * With it on, DEADBAND_SENS4 ~3 is enough instead of 10. */
#define FILTER_ENABLE         1      /* at start-up, 1: on, 0: off (all steps below); the host can switch it: "filter on" / "filter off" */
#define FILTER_REJECT_8192    1      /* a reading of exactly 8192 (PGA input open, TIA 2 fault) keeps the previous reading */
#define FILTER_NULL_AVG       8      /* null = mean of the last N frames per TIA, 1 = off; restarts when the level changes */
#define FILTER_EURO           1      /* adaptive low-pass per taxel (1-euro filter) */
#define FILTER_EURO_MIN_HZ    2.0    /* cutoff at rest: lower = calmer but slower */
#define FILTER_EURO_BETA      0.01   /* cutoff rises by this x speed (output counts/s): a fast press passes almost unfiltered */
#define FILTER_EURO_DCUT_HZ   1.0    /* smoothing of the speed estimate */

/* PGA gain of the 4 amplifier channels (OPAMP1/2/4/6 in inverting PGA mode): 1, 3 or 7.
 * Higher = a light touch gives more ADC counts while the ADC noise stays the same, and the output is that much
 * more sensitive (a lower OUTPUT_SENSITIVITY gives the old range). A hard press reaches the PGA limit sooner: ranging
 * steps down earlier and the hardest press that fits at DAC scale 0 shrinks by the same factor.
 * 15 and up: the CAL resistor clips at full drive, so the start-up drive measurement fails.
 * PGA_GAIN_LIGHT is used while the board runs at SENS_LEVEL_LIGHT ("sens light", and at start-up when OUTPUT_SENSITIVITY
 * is that level), PGA_GAIN at every other level, so full and medium keep their range for hard presses.
 * The gain switches at a frame boundary; the start-up CAL measurement measures the real ratio, so a switch gives no jump. */
#define PGA_GAIN            3      /* full and medium */
#define PGA_GAIN_LIGHT      7      /* "sens light" */

/* CAL scale factors: at start-up measure the real drive of every DAC scale
 * with the CAL resistor, so a scale switch gives no jump in the output. */
#define CAL_SCALE_ENABLE    1       /* 1: measured drive, 0: nominal from the DAC codes */

/* Diagnostic line after every values line, for the Tests tab of tools/pressure_visualizer.html:
 * "#d" + frame counter, DAC scale per row, null and CAL per TIA, raw per cell, drive per scale (~300 bytes).
 * Other readers of the USB line must skip lines that start with '#'. */
#define OUTPUT_DIAG         0      /* 1: on, 0: off */

/* Settling capture for the Tests tab (testplan A3.7, B1.6, B1.7): on "settle" from the host the scan pauses
 * ~10 s and "#t" lines give the TIA error (reading - settled reference) against the delay after each switch.
 * Does nothing until asked. */
#define SETTLE_TEST         0     /* 1: on, 0: off */

/* Glove wiring case (hardware plan section 5): how the Loomia breakout is plugged into P2.
 * The taxel order of the output is the same in every case (taxel 0 = A1 ... 28 = H8).
 *   1: ROW_0..8 = A..I, column pins 0..8 = 1..9   ("1 A" end at P2 pins 1/2)
 *   2: ROW_0..8 = I..A, column pins 0..8 = 9..1
 *   3: ROW_0..8 = 1..9, column pins 0..8 = A..I
 *   4: ROW_0..8 = 9..1, column pins 0..8 = I..A
 * Find it once: press C3, then G7; only the case where both light up their own taxel is right. */
#define GLOVE_WIRING_CASE   1

/* USB output protocol.
 *   0: text lines (values + "#d" 7 "#c"), for tools/pressure_visualizer.html; MANUS Core reads it too, but takes
 *      the side from its own textStreamSide setting.
 *   1: framed protocol of MANUS Core (PROTOCOL.md): the board reports GLOVE_SIDE itself. No text lines, no "#d" / "#c";
 *      Core sets the sensitivity with its Sensitivity frame (0x14) instead of the "sens" lines. */
#define OUTPUT_PROTOCOL     1
#define GLOVE_SIDE          2      /* framed only: 1 left, 2 right (0 = unknown: Core drops the data) */

#endif /* APP_CONFIG_H */
