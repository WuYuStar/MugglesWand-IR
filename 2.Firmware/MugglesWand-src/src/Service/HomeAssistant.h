#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int kFirstHaAction = 8;
constexpr int kLegacyHaSceneCount = 4;
constexpr int kExtraHaFirstAction = 44;
constexpr int kMaxHaScenes = 16;
constexpr int kHaSceneNameMaxBytes = 48;
// 8..11: HA scenes 1..4; 12..43: 32 IR signals; 44..55: HA scenes 5..16.
constexpr int kLastGestureAction = kExtraHaFirstAction + (kMaxHaScenes - kLegacyHaSceneCount) - 1;

constexpr bool ha_action_valid(int action)
{
    return (action >= kFirstHaAction && action < kFirstHaAction + kLegacyHaSceneCount) ||
           (action >= kExtraHaFirstAction && action <= kLastGestureAction);
}

constexpr int ha_action_to_scene(int action)
{
    return (action >= kFirstHaAction && action < kFirstHaAction + kLegacyHaSceneCount)
               ? (action - kFirstHaAction + 1)
               : ((action >= kExtraHaFirstAction && action <= kLastGestureAction)
                      ? (kLegacyHaSceneCount + (action - kExtraHaFirstAction) + 1)
                      : 0);
}

constexpr int ha_scene_to_action(int scene)
{
    return (scene >= 1 && scene <= kLegacyHaSceneCount)
               ? (kFirstHaAction + scene - 1)
               : ((scene > kLegacyHaSceneCount && scene <= kMaxHaScenes)
                      ? (kExtraHaFirstAction + (scene - kLegacyHaSceneCount - 1))
                      : -1);
}

enum class HaState : uint8_t { Disabled, ConnectingWifi, ConnectingMqtt, Discovering, Ready, Unavailable };
enum class HaSave : uint8_t { Saved, Invalid, StorageError };

void ha_init();
void ha_start();
bool ha_uses_wifi();
HaState ha_state();
HaSave ha_save(char *fields); // enabled, SSID, Wi-Fi key, broker, port, user, MQTT key
bool ha_send(int action); // -1 sends a test event; local actions are never queued.
int ha_scene_count();
bool ha_scene_name(int index, char *out, size_t capacity);
bool ha_scene_add();
bool ha_scene_remove_last();
bool ha_scene_set_name(int index, const char *name);
