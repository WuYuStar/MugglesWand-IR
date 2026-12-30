#pragma once
#include "AnimationBase.hpp"
#include <cmath>
#include <stdint.h>

/**
 * @brief 飞来咒动画（Accio，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 多束召唤星火从杖尖加速向握柄端牵引汇聚，并在握柄处凝结成柔和爆发光团。
 * 全程基于动态 numLeds 渲染，支持任意灯珠数量且严格防越界。
 */
class AnimAccio : public AnimationBase
{
private:
    CRGB _color;
    uint32_t _durationMs;

    static constexpr uint8_t kSparkCount = 5;

public:
    /**
     * @param color      召唤光效颜色
     * @param durationMs 动画总时长（毫秒，默认 500）
     */
    AnimAccio(CRGB color = CRGB::White, uint32_t durationMs = 500)
        : _color(color),
          _durationMs(durationMs == 0 ? 1 : durationMs) {}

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
        const float maxIdx = static_cast<float>(numLeds - 1);
        float trailLen = static_cast<float>(numLeds) * 0.16f;
        if (trailLen < 2.0f)
            trailLen = 2.0f;

        // 1. 多束错峰牵引星火：从杖尖向握柄做 ease-in 二次加速牵引
        for (uint8_t s = 0; s < kSparkCount; ++s)
        {
            const float launch = static_cast<float>(s) * 0.09f;
            const float flight = 0.56f;
            if (t < launch || t >= launch + flight)
                continue;

            const float u = (t - launch) / flight; // 0 -> 1
            const float accel = u * u;             // 越靠近握柄牵引越快
            const float pos = maxIdx * (1.0f - accel);

            // 单束星火包络：柔和入场，抵达握柄前达到最亮
            const float sparkEnv = std::sin(u * 3.14159265f);
            const float shimmer = 0.85f + 0.15f * std::sin((u * 18.0f) + static_cast<float>(s) * 2.1f);
            const float gain = sparkEnv * shimmer;

            for (uint16_t i = 0; i < numLeds; ++i)
            {
                // 拖尾留在星火后方（更靠近杖尖的一侧：i >= pos）
                const float dist = static_cast<float>(i) - pos;
                float weight = 0.0f;
                if (dist >= -1.2f && dist < 0.0f)
                {
                    weight = 1.0f + (dist / 1.2f);
                }
                else if (dist >= 0.0f && dist < trailLen)
                {
                    const float norm = 1.0f - (dist / trailLen);
                    weight = norm * norm;
                }

                if (weight > 0.0f)
                {
                    const uint8_t br = static_cast<uint8_t>(weight * gain * 72.0f + 0.5f);
                    if (br > 0)
                    {
                        CRGB pixel = _color;
                        pixel.nscale8(br);
                        leds[i] += pixel;
                    }
                }
            }
        }

        // 2. 握柄端汇聚光团：星火陆续到达后在握柄处凝结并平滑散去
        if (t > 0.35f)
        {
            const float g = (t - 0.35f) / 0.65f; // 0 -> 1
            const float coreEnv = std::sin(g * 3.14159265f);
            float coreSpan = static_cast<float>(numLeds) * 0.24f;
            if (coreSpan < 2.0f)
                coreSpan = 2.0f;

            for (uint16_t i = 0; i < numLeds; ++i)
            {
                const float fi = static_cast<float>(i);
                if (fi >= coreSpan)
                    break;
                const float falloff = 1.0f - (fi / coreSpan);
                const uint8_t br = static_cast<uint8_t>(falloff * falloff * coreEnv * 88.0f + 0.5f);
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
