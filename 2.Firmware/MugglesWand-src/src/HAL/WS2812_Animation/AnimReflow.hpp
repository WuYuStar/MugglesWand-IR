#pragma once
#include "AnimationBase.hpp"
#include <stdint.h>

/**
 * @brief 回流动画（Reflow，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 与 AnimFlow 方向相反：从杖尖（numLeds - 1）流回握柄（0），带平滑拖尾衰减与头部高光。
 * 全程基于动态 numLeds 渲染，支持 35~45 任意灯珠数量且严格防越界。
 */
class AnimReflow : public AnimationBase
{
private:
    CRGB _color;
    uint8_t _speedFactor;
    uint8_t _tailLength;

public:
    /**
     * @param color       光流颜色
     * @param speedFactor 速度因子（1~255，越大越快，默认 20）
     * @param tailLength  拖尾长度（灯珠数，1~255，默认 20）
     */
    AnimReflow(CRGB color = CRGB::White, uint8_t speedFactor = 20, uint8_t tailLength = 20)
        : _color(color),
          _speedFactor(speedFactor == 0 ? 1 : speedFactor),
          _tailLength(tailLength == 0 ? 1 : tailLength) {}

    void update(CRGB *leds, uint16_t numLeds) override
    {
        if (!leds || numLeds == 0)
        {
            _isFinished = true;
            return;
        }

        const uint32_t elapsed = millis() - _startTime;
        // 10ms 帧率下 speedFactor=20 约 2 灯珠/帧，与 AnimFlow 速度标度一致
        const float travel = static_cast<float>(elapsed) * static_cast<float>(_speedFactor) * 0.01f;
        const float head = static_cast<float>(numLeds - 1) - travel;

        // 整个拖尾已完全滑出握柄端（索引 0 以下），动画结束
        if (head + static_cast<float>(_tailLength) < 0.0f)
        {
            _isFinished = true;
            return;
        }

        const float tailF = static_cast<float>(_tailLength);
        for (uint16_t i = 0; i < numLeds; ++i)
        {
            // 拖尾位于头部向杖尖一侧（i >= head）
            const float dist = static_cast<float>(i) - head;
            if (dist >= 0.0f && dist < tailF)
            {
                const float norm = 1.0f - (dist / tailF);
                const float smooth = norm * norm; // 平滑二次衰减拖尾
                uint8_t brightness = static_cast<uint8_t>(smooth * 92.0f + 0.5f);
                if (brightness > 0)
                {
                    CRGB pixel = _color;
                    pixel.nscale8(brightness);
                    leds[i] += pixel;
                }

                // 光流前锋叠加一抹柔和白光高光，增强回流锐利感
                if (dist < 1.5f)
                {
                    const float headGlow = 1.0f - (dist / 1.5f);
                    CRGB tip = CRGB::White;
                    tip.nscale8(static_cast<uint8_t>(headGlow * 36.0f));
                    leds[i] += tip;
                }
            }
        }
    }
};
