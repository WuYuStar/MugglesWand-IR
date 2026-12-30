#pragma once
#include "AnimationBase.hpp"
#include <cmath>
#include <stdint.h>

/**
 * @brief 回波动画（Echo，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 双脉冲从魔杖中心同步向两端（握柄与杖尖）扩散，抵达两端后弹回并重新汇聚于中心。
 * 全程基于动态 numLeds 渲染，支持任意灯珠数量且严格防越界。
 */
class AnimEcho : public AnimationBase
{
private:
    CRGB _color;
    uint32_t _durationMs;

public:
    /**
     * @param color      回波颜色
     * @param durationMs 动画总时长（毫秒，默认 500）
     */
    AnimEcho(CRGB color = CRGB::White, uint32_t durationMs = 500)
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
        const float center = static_cast<float>(numLeds - 1) * 0.5f;

        // 前半程从中心弹向两端（0 -> 1），后半程从两端回弹回中心（1 -> 0）
        float radial = 0.0f;
        if (t < 0.5f)
        {
            const float u = t * 2.0f;
            radial = std::sin(u * 1.5707963f); // ease-out 扩散
        }
        else
        {
            const float u = (t - 0.5f) * 2.0f;
            radial = std::cos(u * 1.5707963f); // 弹回汇聚
        }

        const float posA = center - radial * center;
        const float posB = center + radial * center;

        float halfWidth = static_cast<float>(numLeds) * 0.14f;
        if (halfWidth < 2.0f)
            halfWidth = 2.0f;

        // 时间包络：快速起振、两端反弹与回聚时带柔和余晖
        float env = 1.0f;
        if (t < 0.08f)
            env = t / 0.08f;
        else if (t > 0.78f)
            env = (1.0f - t) / 0.22f;

        for (uint16_t i = 0; i < numLeds; ++i)
        {
            const float fi = static_cast<float>(i);
            const float dA = std::fabs(fi - posA);
            const float dB = std::fabs(fi - posB);

            float intensity = 0.0f;
            if (dA < halfWidth)
            {
                const float c = 0.5f * (1.0f + std::cos((dA / halfWidth) * 3.14159265f));
                intensity += c * c;
            }
            if (dB < halfWidth)
            {
                const float c = 0.5f * (1.0f + std::cos((dB / halfWidth) * 3.14159265f));
                intensity += c * c;
            }
            if (intensity > 1.0f)
                intensity = 1.0f;

            const uint8_t brightness = static_cast<uint8_t>(intensity * env * 100.0f + 0.5f);
            if (brightness > 0)
            {
                CRGB pixel = _color;
                pixel.nscale8(brightness);
                leds[i] += pixel;
            }
        }
    }
};
