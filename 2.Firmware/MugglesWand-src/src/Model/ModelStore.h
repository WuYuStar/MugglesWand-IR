#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ModelCatalog.h"

// Legacy wire header kept solely for source compatibility with ModelHttp.cpp (not used in 7.0).
struct ModelPackageHeader {
    char magic[8];
    uint32_t version, classes, modelBytes, contract;
    float mean[2], std[2];
    char labels[16][64];
    uint8_t reserved[24];
};
static_assert(sizeof(ModelPackageHeader) == 1088, "Legacy wire header size");

constexpr uint32_t kGestureContract = 3; // 7.0 on-device 99-byte tangent-angle DTW engine

struct GestureDecisionPolicy {
    float minScore;
    float minMargin;
    bool rejectBackground;
};

namespace ModelStore {
constexpr size_t MaxModelBytes = 0;
constexpr size_t MaxPackageBytes = sizeof(ModelPackageHeader) + 32;

struct Status {
    bool busy, storage;
    uint32_t ticket;
    int percent;
    char phase[20], message[180], nextHash[65];
};

uint8_t *allocate(size_t size);
void init();
void use_builtin();
uint32_t contract();
GestureDecisionPolicy decision_policy();
const char *active_hash();
bool from_storage();
bool busy();
Status status();
bool reserve(void *owner, uint32_t &ticket);
void cancel(void *owner);
bool submit(void *owner, uint8_t *payload, size_t size);
bool validate(const uint8_t *data, size_t size, char *error, size_t capacity, bool runModel = true);
} // namespace ModelStore
