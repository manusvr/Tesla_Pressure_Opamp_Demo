#include "command.h"

#include <stdbool.h>
#include <string.h>

#include "app_config.h"
#include "settle.h"

static volatile uint8_t sensitivity = OUTPUT_SENSITIVITY;    /* start-up level, the host can change it */

static bool starts_with(const uint8_t *buf, uint32_t len, const char *word)
{
    size_t n = strlen(word);
    return len >= n && memcmp(buf, word, n) == 0;
}

void command_receive(const uint8_t *buf, uint32_t len)      /* USB interrupt: only sets flags */
{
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
}

uint8_t command_sensitivity(void)
{
    return sensitivity;
}
