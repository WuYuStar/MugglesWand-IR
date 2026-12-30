#pragma once
#include "AnimationBase.hpp"
#include <cmath>
#include <stdint.h>

/**
 * @brief 涟漪动画（Ripple，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 多重正/余弦波纹从中心向外逐层荡漾扩散（默认 waves = 3，亦支持 reverse 向内收缩）。
 * 全程基于动态 numLeds 渲染，支持任意灯珠数量且严格防越界。
 */
class AnimRipple : public AnimationBase
{
private:
    CRGB _color;
    uint32_t _durationMs;
    uint8_t _waves;
    bool _reverse;

public:
    /**
     * @param color      涟漪颜色
     * @param durationMs 动画总时长（毫秒，默认 600）
     * @param waves      波纹数量（1~5，默认 3）
     * @param reverse    false=中心向外扩散，true=两端向中心收缩
     */
    AnimRipple(CRGB color = CRGB::White, uint32_t durationMs = 600,
               uint8_t waves = 3, bool reverse = false)
        : _color(color),
          _durationMs(durationMs == 0 ? 1 : durationMs),
          _waves(waves == 0 ? 1 : (waves > 5 ? 5 : waves)),
          _reverse(reverse) {}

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
        const float maxDist = center > 0.5f ? center : 1.0f;
        const float wavesF = static_cast<float>(_waves);
        const float env = std::sin(t * 3.14159265f);

        // 波前逐步铺开，首帧即可见，随后铺满整根魔杖
        const float wavefront = 0.22f + t * 1.15f;

        for (uint16_t i = 0; i < numLeds; ++i)
        {
            const float d = std::fabs(static_cast<float>(i) - center) / maxDist; // 0(中心) .. 1(两端)
            const float frontDist = _reverse ? (1.0f - d) : d;
            if (frontDist > wavefront)
                continue;

            const float edgeFade = (wavefront - frontDist) < 0.18f
                                       ? (wavefront - frontDist) / 0.18f
                                       : 1.0f;

            const float phase = _reverse
                                    ? (d * wavesF + t * wavesF) * 6.2831853f
                                    : (d * wavesF - t * wavesF) * 6.2831853f;

            // 余弦波峰平方化，让每一道涟漪清晰分明
            const float crest = 0.5f * (1.0f + std::cos(phase));
            const float intensity = crest * crest * edgeFade * env;
            const uint8_t br = static_cast<uint8_t>(intensity * 96.0f + 0.5f);
            if (br > 0)
            {
                CRGB pixel = _color;
                pixel.nscale8(br);
                leds[i] += pixel;
            }
        }
    }
};
