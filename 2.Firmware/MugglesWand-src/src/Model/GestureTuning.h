#pragma once

#include <stdint.h>

namespace GestureTuning {

struct Settings {
    uint8_t scorePercent;
    uint8_t motionTenths;
    uint8_t startSamples;
    uint8_t endSamples;
};

constexpr int kMaxEndSamples = 20;
constexpr Settings defaults{60, 20, 20, 10};

constexpr uint32_t packed(Settings settings)
{
    return uint32_t(settings.scorePercent) | (uint32_t(settings.motionTenths) << 8) |
           (uint32_t(settings.startSamples) << 16) | (uint32_t(settings.endSamples) << 24);
}

void init();
Settings configured();
Settings active();
void activate(Settings settings);
bool parse(const char *text, Settings &settings);
bool save(Settings settings);

}
