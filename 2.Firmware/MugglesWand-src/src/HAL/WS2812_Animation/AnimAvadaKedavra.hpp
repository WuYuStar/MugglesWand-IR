#pragma once
#include "AnimationBase.hpp"
#include <cmath>
#include <stdint.h>

/**
 * @brief 阿瓦达啃大瓜动画（Avada Kedavra，fx 类型一次性灯效，播放完毕自销毁）
 *
 * 炽烈祖母绿（#00FF00）闪电劈击：
 *   1. 极速绿电箭矢贯通魔杖并伴随炙白前锋；
 *   2. 双重剧烈电闪照亮全杖，叠加锯齿状电流明暗起伏；
 *   3. 高压电弧噼啪噼啪衰减熄灭。
 * 全程基于动态 numLeds 渲染，支持任意灯珠数量且严格防越界。
 */
class AnimAvadaKedavra : public AnimationBase
{
private:
    CRGB _color;
    uint32_t _durationMs;
    uint8_t _brightness;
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
     * @param color      闪电颜色（默认 #00FF00）
     * @param durationMs 动画总时长（毫秒，默认 400）
     * @param brightness 峰值亮度（80~255，默认 255）
     */
    AnimAvadaKedavra(CRGB color = CRGB(0x00FF00), uint32_t durationMs = 400, uint8_t brightness = 255)
        : _color(color),
          _durationMs(durationMs == 0 ? 1 : durationMs),
          _brightness(brightness < 80 ? 80 : brightness),
          _seed(0x5A17C39Du) {}

    void init() override
    {
        AnimationBase::init();
        _seed = hash32(_startTime ^ 0x27D4EB2Du);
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
        const float maxScale = static_cast<float>(_brightness) / 255.0f;
        // 20ms 一跳的电弧随机帧号，产生凌厉的高压电裂闪烁
        const uint32_t arcTick = elapsed / 20u;

        if (t < 0.18f)
        {
            // ===== 阶段 1：极速绿电劈射（握柄 -> 杖尖） =====
            const float u = t / 0.18f;
            const float boltHead = u * static_cast<float>(numLeds - 1);
            for (uint16_t i = 0; i < numLeds; ++i)
            {
                const float fi = static_cast<float>(i);
                if (fi <= boltHead + 1.0f)
                {
                    const uint32_t h = hash32(_seed ^ (arcTick * 131u) ^ (static_cast<uint32_t>(i) * 977u));
                    const float jag = 0.65f + 0.35f * (static_cast<float>(h & 0xFFu) / 255.0f);
                    const uint8_t br = static_cast<uint8_t>(jag * maxScale * 185.0f);
                    CRGB bolt = _color;
                    bolt.nscale8(br);
                    leds[i] += bolt;

                    // 闪电前锋炙白高光
                    const float headDist = std::fabs(fi - boltHead);
                    if (headDist < 2.2f)
                    {
                        const uint8_t hot = static_cast<uint8_t>((1.0f - headDist / 2.2f) * maxScale * 110.0f);
                        CRGB core = CRGB::White;
                        core.nscale8(hot);
                        leds[i] += core;
                    }
                }
            }
        }
        else if (t < 0.44f)
        {
            // ===== 阶段 2：双重高压绿闪 =====
            const float u = (t - 0.18f) / 0.26f; // 0 -> 1
            // 双脉冲峰值（u ≈ 0.12 与 u ≈ 0.64）
            const float pulse1 = std::exp(-((u - 0.12f) * (u - 0.12f)) / 0.025f);
            const float pulse2 = 0.85f * std::exp(-((u - 0.64f) * (u - 0.64f)) / 0.030f);
            float flash = pulse1 + pulse2;
            if (flash > 1.0f)
                flash = 1.0f;

            for (uint16_t i = 0; i < numLeds; ++i)
            {
                const uint32_t h = hash32(_seed ^ (arcTick * 313u) ^ (static_cast<uint32_t>(i) * 1597u));
                const float jag = 0.55f + 0.45f * (static_cast<float>(h & 0xFFu) / 255.0f);
                const uint8_t br = static_cast<uint8_t>(flash * jag * maxScale * 190.0f);
                if (br > 0)
                {
                    CRGB bolt = _color;
                    bolt.nscale8(br);
                    leds[i] += bolt;
                }

                // 闪电主峰瞬间点缀细微高能闪白节点
                if (flash > 0.72f && ((h >> 8) & 0x07u) == 0u)
                {
                    CRGB core = CRGB::White;
                    core.nscale8(static_cast<uint8_t>(flash * maxScale * 75.0f));
                    leds[i] += core;
                }
            }
        }
        else
        {
            // ===== 阶段 3：电弧噼啪衰减熄灭 =====
            const float u = (t - 0.44f) / 0.56f; // 0 -> 1
            const float decay = (1.0f - u) * (1.0f - u);
            // 随着衰减进行，电弧占比逐步稀疏
            const uint32_t threshold = static_cast<uint32_t>(24.0f + decay * 150.0f);

            for (uint16_t i = 0; i < numLeds; ++i)
            {
                const uint32_t h = hash32(_seed ^ (arcTick * 619u) ^ (static_cast<uint32_t>(i) * 2654435761u));
                const uint32_t r = h & 0xFFu;
                float intensity = decay * 0.22f; // 残余翠绿余辉

                if (r < threshold)
                {
                    // 跳跃电弧爆闪
                    const float arc = 0.55f + 0.45f * (static_cast<float>((h >> 8) & 0xFFu) / 255.0f);
                    intensity = decay * arc;
                }

                const uint8_t br = static_cast<uint8_t>(intensity * maxScale * 145.0f);
                if (br > 0)
                {
                    CRGB spark = _color;
                    spark.nscale8(br);
                    leds[i] += spark;
                }
            }
        }
    }
};
