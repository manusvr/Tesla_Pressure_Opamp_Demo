# Baseline before ADC option A (for comparison)

Source: `report.html` in this folder (copied from Downloads/glove-test-report-2026-11-16-17-41-02.html, 34 results, 16 Nov 2026 17:00 - 18:41).

Firmware at the 18:24 - 18:36 runs: 170 MHz PLL, ADC clock PCLK/4 = 42.5 MHz, **256x oversampling, shift 6, 47.5-cycle samples
(1.1 us)**, OUTPUT_SENSITIVITY 4, DEADBAND_LEVEL 5, TARE_QUIET_LEVEL 22, TARE_STABLE_BAND 1, OUTPUT_DIAG 1.
Runs 17:00 - 17:58: 16 MHz HSI, ADC 16x shift 2, sampling 47.5 cycles at 8 MHz (5.9 us).

| Run | Frame rate | CAL step noise | Null noise | Taxel raw noise (median) | Pads not 0 at rest (peak) | Deadband needed |
|---|---|---|---|---|---|---|
| 17:58 (16 MHz, 16x) | 94.6 Hz | 4.76 | 1.25 | 3.91 counts (x0.83 CAL) | 2 (peak 9) | 6 |
| 18:31 (170 MHz, 256x, 1.1 us) | 121.4 Hz | 4.96 | 3.78 | 0.92 counts (x0.18 CAL) | 11 (peak 73) | 18 |

What to compare after option A (128x, shift 5, 92.5-cycle samples = 2.2 us):
- channel 2 (TIA 2 = OPAMP4 -> ADC5: A3, C3, D3, B3, H7, G7, I7): noise x CAL was 2.8 - 4.6, the other pads 0.14 - 0.3;
  target: the same as the other pads.
- pads not 0 at rest: the 7 channel-2 pads flickered up to 21 - 37; B4 (31) and G8 (9) sat still above 0 (start-up
  creep x sensitivity 4 above TARE_QUIET_LEVEL, not noise); I7 both.
- deadband needed at the rest scale: 18 (driven by channel 2).

## Pad comparison at rest, 18:31:59 (256x, 1.1 us samples)
```
Taxel   row  TIA  resting R  noise ×CAL  wander  mains ×CAL       outlier
------  ---  ---  ---------  ----------  ------  ----------  ------------
t0 A1     8    0     > 2 MΩ        0.14    0.01        0.07              
t1 B1     7    0     229 kΩ        0.17    0.05        0.09              
t2 A2     8    3     534 kΩ        0.15    0.02        0.10              
t3 B2     7    3     > 2 MΩ        0.16    0.01        0.14              
t4 A3     8    2     778 kΩ        3.76    0.15        2.28   noise mains
t5 C2     6    3    1970 kΩ        0.20    0.06        0.11              
t6 C5     6    0      82 kΩ        0.16    0.03        0.09              
t7 D5     5    0      96 kΩ        0.21    0.07        0.09              
t8 C3     6    2     304 kΩ        3.96    0.10        2.29   noise mains
t9 D3     5    2     239 kΩ        3.47    0.12        3.09   noise mains
t10 D4    5    1     973 kΩ        0.15    0.01        0.12              
t11 C4    6    1     415 kΩ        0.18    0.05        0.10              
t12 B4    7    1     111 kΩ        0.17    0.03        0.08              
t13 B3    7    2     592 kΩ        2.77    0.30        1.31  noise wander
t14 E6    4    3     340 kΩ        0.15    0.01        0.10              
t15 E5    4    0     232 kΩ        0.14    0.02        0.09              
t16 F6    3    3     > 2 MΩ        0.14    0.01        0.13              
t17 F5    3    0     207 kΩ        0.15    0.03        0.09              
t18 E4    4    1     222 kΩ        0.17    0.02        0.10              
t19 H7    1    2     782 kΩ        3.06    0.12        1.81         noise
t20 H6    1    3     > 2 MΩ        0.16    0.01        0.13              
t21 G7    2    2    1506 kΩ        3.33    0.16        2.57   noise mains
t22 G6    2    3     113 kΩ        0.31    0.05        0.15              
t23 G8    2    1     375 kΩ        0.27    0.03        0.16              
t24 I7    0    2      71 kΩ        4.55    0.12        2.28   noise mains
t25 I9    0    0     188 kΩ        0.25    0.10        0.11              
t26 H9    1    0     113 kΩ        1.19    0.56        0.10  noise wander
t27 I8    0    1     113 kΩ        0.18    0.04        0.09              
t28 H8    1    1      64 kΩ        0.19    0.05        0.09              </pre></details></div>
```

## Noise at rest: output values, 18:31:51
```
Taxel    mean    std  min  max  p-p  frames > 0
------  -----  -----  ---  ---  ---  ----------
t0 A1    0.00   0.00    0    0    0       0.0 %
t1 B1    0.00   0.00    0    0    0       0.0 %
t2 A2    0.00   0.00    0    0    0       0.0 %
t3 B2    0.00   0.00    0    0    0       0.0 %
t4 A3    6.38   7.07    0   23   23      63.0 %
t5 C2    0.00   0.00    0    0    0       0.0 %
t6 C5    0.00   0.00    0    0    0       0.0 %
t7 D5    0.00   0.00    0    0    0       0.0 %
t8 C3   12.39  11.01    0   33   33      63.0 %
t9 D3   14.68  11.11    0   37   37      68.0 %
t10 D4   0.01   0.32    0   10   10       0.1 %
t11 C4   0.00   0.00    0    0    0       0.0 %
t12 B4  31.80   0.49   31   34    3     100.0 %
t13 B3   8.92   6.04    0   28   28      74.8 %
t14 E6   0.00   0.00    0    0    0       0.0 %
t15 E5   0.00   0.00    0    0    0       0.0 %
t16 F6   0.00   0.00    0    0    0       0.0 %
t17 F5   0.00   0.00    0    0    0       0.0 %
t18 E4   0.00   0.00    0    0    0       0.0 %
t19 H7   3.40   7.51    0   21   21      17.8 %
t20 H6   0.00   0.00    0    0    0       0.0 %
t21 G7   3.69   5.63    0   23   23      43.3 %
t22 G6   0.09   0.82    0    9    9       1.2 %
t23 G8   8.77   0.89    6   12    6     100.0 %
t24 I7  54.77  12.48   38   73   35     100.0 %
t25 I9   0.00   0.00    0    0    0       0.0 %
t26 H9   0.00   0.00    0    0    0       0.0 %
t27 I8   0.00   0.00    0    0    0       0.0 %
t28 H8   0.00   0.00    0    0    0       0.0 %
```