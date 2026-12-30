#pragma once
#include <stddef.h>
#include <stdint.h>
#include "GestureTemplate.h"

namespace GestureStore {

// Mounts LittleFS on the existing "spiffs" partition and loads /gestures.bin.
// Seeds built-in 13 default templates on first boot or if storage is corrupt.
bool init();

bool storageReady();
bool busy();

size_t count();
bool getEntry(uint8_t idx, GestureEngine::GestureEntry &out);
size_t snapshotAll(GestureEngine::GestureEntry *out,
                   size_t maxEntries,
                   float &acceptThreshold,
                   float &marginThreshold);

// Thread-safe pointer to cached NUL-terminated UTF-8 gesture name ("" if out of range).
const char *label(int idx);

float acceptThreshold();
float marginThreshold();
bool setThresholds(float acceptThreshold, float marginThreshold);

// CRUD operations (persisted atomically to /gestures.bin via /gestures.tmp + CRC32).
int create(const char *name);
bool remove(uint8_t idx);
bool rename(uint8_t idx, const char *name);
bool setSamples(uint8_t idx,
                const uint8_t sigs[][GestureEngine::kSignatureLen],
                uint8_t sampleCount,
                bool appendMode);
bool deleteSample(uint8_t idx, uint8_t sampleIdx);
bool resetDefaults();

// Thread-safe matching & conflict check against the in-memory store (zero heap allocation).
GestureEngine::MatchResult match(const uint8_t query[GestureEngine::kSignatureLen]);
bool checkTemplateConflict(uint8_t excludeGesture,
                           const uint8_t sig[GestureEngine::kSignatureLen],
                           uint8_t &conflictGesture,
                           float &conflictScore);

} // namespace GestureStore
