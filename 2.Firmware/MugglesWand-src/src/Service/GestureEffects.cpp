#include "GestureEffects.h"
#include "HAL/HAL.h"
#include "HAL/WS2812_Animation/AnimAccio.hpp"
#include "HAL/WS2812_Animation/AnimAguamenti.hpp"
#include "HAL/WS2812_Animation/AnimAvadaKedavra.hpp"
#include "HAL/WS2812_Animation/AnimDots.hpp"
#include "HAL/WS2812_Animation/AnimEcho.hpp"
#include "HAL/WS2812_Animation/AnimFlow.hpp"
#include "HAL/WS2812_Animation/AnimGestureFx.hpp"
#include "HAL/WS2812_Animation/AnimRainbow.hpp"
#include "HAL/WS2812_Animation/AnimReflow.hpp"
#include "HAL/WS2812_Animation/AnimRipple.hpp"

void gesture_effect_play(int id) {
    if (id==0) { HAL::ws2812_start_fx(nullptr);return; }
    if (id<1 || id>kGestureEffectMax) return;
    constexpr uint32_t colors[]={0xFF2020,0x20FF50,0xFFD000,0xA84CFF,0xFF60B5,0x3080FF,0x28E8D8,0xFFFFFF};
    if (id<=8) HAL::ws2812_start_fx(new AnimFlow(CRGB(colors[id-1])));
    else if (id<=24) HAL::ws2812_start_fx(new AnimGestureFx((id-1)/8,CRGB(colors[(id-1)%8])));
    else if (id==25) HAL::ws2812_start_fx(new AnimGestureFx(3,CRGB::White));
    else {
        switch (id) {
            case 26: HAL::ws2812_start_fx(new AnimReflow(CRGB(0xA0E8FF), 16, 20)); break;
            case 27: HAL::ws2812_start_fx(new AnimEcho(CRGB(0x60A0FF), 650)); break;
            case 28: HAL::ws2812_start_fx(new AnimAccio(CRGB(0xFFD060), 600)); break;
            case 29: HAL::ws2812_start_fx(new AnimDots(CRGB(0xFFF4D0), 600, 55)); break;
            case 30: HAL::ws2812_start_fx(new AnimRipple(CRGB(0xA860FF), 700, 3, false)); break;
            case 31: HAL::ws2812_start_fx(new AnimRainbow(700, 140)); break;
            case 32: HAL::ws2812_start_fx(new AnimAguamenti(CRGB(0x00D8FF), 650, 3)); break;
            case 33: HAL::ws2812_start_fx(new AnimAvadaKedavra(CRGB(0x00FF00), 500, 255)); break;
            default: break;
        }
    }
}
