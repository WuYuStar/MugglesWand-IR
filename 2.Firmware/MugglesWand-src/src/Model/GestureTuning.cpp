#include "GestureTuning.h"
#include <Preferences.h>
#include <atomic>

namespace GestureTuning {
namespace {
constexpr char storageName[] = "wand-gesture";
constexpr char storageKey[] = "tuning-v1";
std::atomic<uint32_t> savedWord{packed(defaults)};
std::atomic<uint32_t> activeWord{packed(defaults)};

Settings unpack(uint32_t word)
{
    return {uint8_t(word), uint8_t(word >> 8), uint8_t(word >> 16), uint8_t(word >> 24)};
}

bool valid(Settings settings)
{
    return settings.scorePercent >= 45 && settings.scorePercent <= 95 &&
           settings.motionTenths >= 14 && settings.motionTenths <= 30 &&
           settings.startSamples >= 10 && settings.startSamples <= 35 &&
           settings.endSamples >= 6 && settings.endSamples <= kMaxEndSamples;
}
}

void init()
{
    Preferences prefs;
    if (!prefs.begin(storageName, true)) return;
    const Settings stored = unpack(prefs.getUInt(storageKey, packed(defaults)));
    prefs.end();
    if (valid(stored)) savedWord.store(packed(stored));
}

Settings configured() { return unpack(savedWord.load()); }
Settings active() { return unpack(activeWord.load()); }
void activate(Settings settings) { activeWord.store(packed(settings)); }

bool parse(const char *text, Settings &settings)
{
    uint8_t values[4];
    for (unsigned i = 0; i < 4; ++i) {
        if (*text < '0' || *text > '9') return false;
        unsigned value = 0;
        do {
            value = value * 10 + (*text++ - '0');
            if (value > 255) return false;
        } while (*text >= '0' && *text <= '9');
        values[i] = value;
        if (*text != (i == 3 ? '\0' : ' ')) return false;
        ++text;
    }
    const Settings candidate{values[0], values[1], values[2], values[3]};
    if (!valid(candidate)) return false;
    settings = candidate;
    return true;
}

bool save(Settings settings)
{
    if (!valid(settings)) return false;
    const uint32_t word = packed(settings);
    if (word == savedWord.load()) return true;
    Preferences prefs;
    if (!prefs.begin(storageName, false)) return false;
    const bool stored = prefs.putUInt(storageKey, word) == sizeof(word);
    prefs.end();
    if (stored) savedWord.store(word);
    return stored;
}
}
