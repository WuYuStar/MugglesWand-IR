#pragma once
#include "AnimationBase.hpp"
#include <cmath>
#include <stdint.h>

/**
 * @brief 清水如泉动画（Aguamenti，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 青碧水色层叠水环从握柄向杖尖连续涌出，波峰带盈白水沫高光，伴随清澈水波底韵。
 * 全程基于动态 numLeds 渲染，支持任意灯珠数量且严格防越界。
 */
class AnimAguamenti : public AnimationBase
{
private:
    CRGB _color;
    uint32_t _durationMs;
    uint8_t _rings;

public:
    /**
     * @param color      水流主色（默认青碧色 #00D8FF）
     * @param durationMs 动画总时长（毫秒，默认 500）
     * @param rings      连续涌出的水环数量（1~6，默认 3）
     */
    AnimAguamenti(CRGB color = CRGB(0x00D8FF), uint32_t durationMs = 500, uint8_t rings = 3)
        : _color(color),
          _durationMs(durationMs == 0 ? 1 : durationMs),
          _rings(rings == 0 ? 1 : (rings > 6 ? 6 : rings)) {}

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
        const float tailFade = t > 0.75f ? (1.0f - t) / 0.25f : 1.0f;

        float wakeLen = static_cast<float>(numLeds) * 0.22f;
        if (wakeLen < 2.5f)
            wakeLen = 2.5f;

        // 1. 底层清泉流韵：柔和青色微光随水流起伏
        const float ambientEnv = std::sin(t * 3.14159265f);
        for (uint16_t i = 0; i < numLeds; ++i)
        {
            const float normPos = numLeds > 1 ? static_cast<float>(i) / maxIdx : 0.0f;
            const float wave = 0.5f + 0.5f * std::sin((normPos * 10.0f) - (t * 14.0f));
            const uint8_t br = static_cast<uint8_t>(ambientEnv * (8.0f + 10.0f * wave));
            if (br > 0)
            {
                CRGB under = _color;
                under.nscale8(br);
                leds[i] += under;
            }
        }

        // 2. 层叠涌出的水环（从握柄 0 流向杖尖 numLeds - 1）
        const float slotSpan = 0.62f;
        const float stagger = _rings > 1 ? (1.0f - slotSpan) / static_cast<float>(_rings - 1) : 0.0f;

        for (uint8_t r = 0; r < _rings; ++r)
        {
            const float startT = static_cast<float>(r) * stagger;
            if (t < startT || t >= startT + slotSpan)
                continue;

            const float u = (t - startT) / slotSpan; // 0 -> 1
            // 水流初速迅捷、后段轻盈舒展
            const float ease = 1.0f - (1.0f - u) * (1.0f - u);
            const float crestPos = ease * (maxIdx + 2.0f);
            const float ringEnv = std::sin(u * 3.14159265f) * tailFade;

            for (uint16_t i = 0; i < numLeds; ++i)
            {
                // dist > 0 表示位于水环波峰后方（水雾拖尾）
                const float dist = crestPos - static_cast<float>(i);
                if (dist >= -1.4f && dist < wakeLen)
                {
                    float body = 0.0f;
                    if (dist < 0.0f)
                    {
                        body = 1.0f + (dist / 1.4f);
                    }
                    else
                    {
                        const float norm = 1.0f - (dist / wakeLen);
                        body = norm * norm;
                    }

                    const uint8_t br = static_cast<uint8_t>(body * ringEnv * 88.0f + 0.5f);
                    if (br > 0)
                    {
                        CRGB aqua = _color;
                        aqua.nscale8(br);
                        leds[i] += aqua;
                    }

                    // 水环波峰处叠加银白水花高光
                    const float absDist = std::fabs(dist);
                    if (absDist < 1.3f)
                    {
                        const float foam = (1.0f - absDist / 1.3f) * ringEnv;
                        const uint8_t foamBr = static_cast<uint8_t>(foam * 44.0f + 0.5f);
                        if (foamBr > 0)
                        {
                            CRGB sparkle(0xB8F8FF);
                            sparkle.nscale8(foamBr);
                            leds[i] += sparkle;
                        }
                    }
                }
            }
        }
    }
};
