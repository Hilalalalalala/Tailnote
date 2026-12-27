// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { TN_CUTOFF = 2, TN_ECO = 5, TN_WARN = 10, TN_BADGE = 20 };
typedef struct {
    int percent, mv, ma;
    bool usb, discharging;
} PowerSample;

typedef struct {
    int percent;
    unsigned low_count, recovery_count;
    bool valid, latched, charging, eco, saying_goodnight;
} PowerGuard;

// Boot and live use the same filter. A latched battery needs >5% to
// resume on its own. Charging or an active USB host permits a dim start.
static inline void power_feed(PowerGuard *p, const PowerSample *sample)
{
    if (!sample || sample->percent < 0 || sample->percent > 100 ||
        sample->mv < 2000 || sample->mv > 4600 ||
        sample->ma < -2000 || sample->ma > 2000) {
        p->low_count = p->recovery_count = 0;
        p->saying_goodnight = false;
        p->valid = false;
        return;
    }
    p->valid = true;
    p->percent = sample->percent;
    p->charging = sample->usb || sample->ma > 0;
    p->eco = p->percent <= TN_ECO;
    if (p->eco) p->recovery_count = 0;
    else if (p->recovery_count < 3) ++p->recovery_count;
    if (p->recovery_count >= 3) p->latched = false;

    const bool draining = !p->charging && (sample->ma < 0 || sample->discharging);
    if (draining && p->percent <= (p->latched ? TN_ECO : TN_CUTOFF)) {
        if (p->low_count < 4) ++p->low_count;
    } else {
        p->low_count = 0;
    }
    p->saying_goodnight = p->low_count >= 3;
}

#ifdef ESP_PLATFORM
const PowerGuard *power_board_state(void);
bool power_board_poll(void);
#endif
