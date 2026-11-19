#ifndef TARE_H
#define TARE_H

#include <stdint.h>
#include "mapping.h"

void tare_apply(uint32_t value[TAXEL_COUNT], uint32_t band);  /* subtract the zero point per taxel, in place; band: TARE_STABLE_BAND(_LIGHT) */
void tare_rescale(uint32_t num, uint32_t den);  /* output sensitivity changed: zero points x num / den */

#endif /* TARE_H */
