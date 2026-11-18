#ifndef TARE_H
#define TARE_H

#include <stdint.h>
#include "mapping.h"

void tare_apply(uint32_t value[TAXEL_COUNT]);  /* subtract the zero point per taxel, in place */
void tare_rescale(uint32_t num, uint32_t den);  /* output sensitivity changed: zero points x num / den */

#endif /* TARE_H */
