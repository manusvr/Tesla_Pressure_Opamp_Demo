#include "command.h"

#include <stdbool.h>
#include <string.h>

#include "app_config.h"
#include "settle.h"
#include "protocol.h"

static volatile uint8_t sensitivity = OUTPUT_SENSITIVITY;    /* start-up level, the host can change it */
static volatile bool filter_on = (FILTER_ENABLE != 0);       /* start-up filter state, the host can change it */

static bool starts_with(const uint8_t *buf, uint32_t len, const char *word)
{
    size_t n = strlen(word);
    return len >= n && memcmp(buf, word, n) == 0;
}

void command_receive(const uint8_t *buf, uint32_t len)      /* USB interrupt: only sets flags */
{
    if (OUTPUT_PROTOCOL == 1)
    {
        protocol_receive(buf, len);
    }
    settle_request(buf, len);

    if (starts_with(buf, len, "sens full"))
    {
        sensitivity = SENS_LEVEL_FULL;
    }
    else if (starts_with(buf, len, "sens medium"))
    {
        sensitivity = SENS_LEVEL_MEDIUM;
    }
    else if (starts_with(buf, len, "sens light"))
    {
        sensitivity = SENS_LEVEL_LIGHT;
    }
    else if (starts_with(buf, len, "filter on"))
    {
        filter_on = true;
    }
    else if (starts_with(buf, len, "filter off"))
    {
        filter_on = false;
    }
}

uint8_t command_sensitivity(void)
{
    return sensitivity;
}

void command_set_sensitivity(uint8_t range)               /* USB interrupt: the framed form of "sens full|medium|light" */
{
    if (range == 0U)
    {
        sensitivity = SENS_LEVEL_FULL;
    }
    else if (range == 1U)
    {
        sensitivity = SENS_LEVEL_MEDIUM;
    }
    else if (range == 2U)
    {
        sensitivity = SENS_LEVEL_LIGHT;
    }
}

bool command_filter(void)
{
    return filter_on;
}
