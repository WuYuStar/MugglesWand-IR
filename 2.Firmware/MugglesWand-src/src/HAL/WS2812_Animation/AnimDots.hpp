#pragma once
#include "AnimationBase.hpp"
#include <cmath>
#include <stdint.h>

/**
 * @brief 光点动画（Dots，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 整根魔杖上随机分布闪烁的魔法星光光点，通过无状态哈希支持任意灯珠数量，
 * 无需固定长度数组且严格防越界。
 */
class AnimDots : public AnimationBase
{
private:
    CRGB _color;
    uint32_t _durationMs;
    uint8_t _density;
    uint32_t _seed;

    static uint32_t hash32(uint32_t x)
    {
        x ^= x >> 16;
        x *= 0x7FEB352Du;
        x ^= x >> 15;
        x *= 0x846CA68Bu;
        x ^= x >> 16;
        return x;
    }

public:
    /**
     * @param color      星光颜色
     * @param durationMs 动画总时长（毫秒，默认 400）
     * @param density    光点密度（1~100，默认 50）
     */
    AnimDots(CRGB color = CRGB::White, uint32_t durationMs = 400, uint8_t density = 50)
        : _color(color),
          _durationMs(durationMs == 0 ? 1 : durationMs),
          _density(density == 0 ? 1 : (density > 100 ? 100 : density)),
          _seed(0xA53C9E21u) {}

    void init() override
    {
        AnimationBase::init();
        _seed = hash32(_startTime ^ 0x9E3779B9u);
    }

    void update(CRGB *leds, uint16_t numLeds) override
    {
        if (!leds || numLeds == 0)
        {
            _isFinished = true;
            return;
        }

        const uint32_t elapsed = millis() - _startTime;
        if (elapsed >= _durationMs)
        {
            _isFinished = true;
            return;
        }

        const float t = static_cast<float>(elapsed) / static_cast<float>(_durationMs);
        const float globalEnv = std::sin(t * 3.14159265f);
        const uint16_t guaranteedIdx = static_cast<uint16_t>(_seed % numLeds);

        for (uint16_t i = 0; i < numLeds; ++i)
        {
            const uint32_t h = hash32(_seed ^ (static_cast<uint32_t>(i) * 2654435761u));
            if ((h % 100u) >= _density && i != guaranteedIdx)
                continue;

            // 每颗星光拥有独立的峰值时刻与闪烁周期，形成错落闪烁感
            const float peakT = 0.16f + (static_cast<float>((h >> 8) & 0xFFu) / 255.0f) * 0.68f;
            const float halfSpan = 0.20f + (static_cast<float>((h >> 16) & 0x3Fu) / 63.0f) * 0.22f;
            const float dt = std::fabs(t - peakT);

            if (dt < halfSpan)
            {
                const float c = 0.5f * (1.0f + std::cos((dt / halfSpan) * 3.14159265f));
                const float twinkle = 0.72f + 0.28f * std::sin((t * 28.0f) + static_cast<float>((h >> 22) & 0x3Fu));
                const float level = c * c * twinkle * (0.45f + 0.55f * globalEnv);
                const uint8_t br = static_cast<uint8_t>(level * 112.0f + 0.5f);
                if (br > 0)
                {
                    CRGB pixel = _color;
                    pixel.nscale8(br);
                    leds[i] += pixel;
                }
            }
        }
    }
};
