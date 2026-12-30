#pragma once
#include "AnimationBase.hpp"
#include <cmath>
#include <stdint.h>

/**
 * @brief 虹光动画（Rainbow，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 平滑流动的彩虹光谱扫过整根魔杖，并叠加柔和棱镜流光与自然淡入淡出包络。
 * 全程基于动态 numLeds 渲染，支持任意灯珠数量且严格防越界。
 */
class AnimRainbow : public AnimationBase
{
private:
    uint32_t _durationMs;
    uint8_t _speed;

public:
    /**
     * @param durationMs 动画总时长（毫秒，默认 500）
     * @param speed      色相滚动速度（1~255，默认 100）
     */
    AnimRainbow(uint32_t durationMs = 500, uint8_t speed = 100)
        : _durationMs(durationMs == 0 ? 1 : durationMs),
          _speed(speed == 0 ? 1 : speed) {}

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

        // 快速明亮登场，末尾平滑淡出
        float env = 1.0f;
        if (t < 0.14f)
            env = t / 0.14f;
        else if (t > 0.65f)
            env = (1.0f - t) / 0.35f;

        const uint8_t baseHue = static_cast<uint8_t>((elapsed * static_cast<uint32_t>(_speed)) / 180u);
        const float sweepPos = t * static_cast<float>(numLeds - 1);
        float sheenWidth = static_cast<float>(numLeds) * 0.25f;
        if (sheenWidth < 2.0f)
            sheenWidth = 2.0f;

        for (uint16_t i = 0; i < numLeds; ++i)
        {
            const uint8_t hue = static_cast<uint8_t>(
                baseHue + (static_cast<uint32_t>(i) * 255u) / static_cast<uint32_t>(numLeds));

            // 沿魔杖掠过的棱镜高光带，增强虹光层次感
            const float dist = std::fabs(static_cast<float>(i) - sweepPos);
            float sheen = 0.0f;
            if (dist < sheenWidth)
            {
                const float c = 0.5f * (1.0f + std::cos((dist / sheenWidth) * 3.14159265f));
                sheen = c * 0.45f;
            }

            const float valF = (56.0f + sheen * 56.0f) * env;
            const uint8_t val = valF > 255.0f ? 255u : static_cast<uint8_t>(valF + 0.5f);
            if (val > 0)
            {
                leds[i] += CHSV(hue, 255, val);
            }
        }
    }
};
