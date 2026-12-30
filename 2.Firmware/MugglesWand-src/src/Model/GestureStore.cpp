#include "GestureStore.h"
#include "GestureDefaultTemplates.h"
#include "Service/DualPrint.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <atomic>
#include <math.h>
#include <string.h>

namespace GestureStore {

namespace {
constexpr const char *kStorePath = "/gestures.bin";
constexpr const char *kTempPath = "/gestures.tmp";
constexpr const char *kBasePath = "/littlefs";
constexpr const char *kPartitionLabel = "spiffs";

SemaphoreHandle_t storeMutex = nullptr;
std::atomic<bool> initialized{false};
std::atomic<bool> fsReady{false};
std::atomic<bool> saving{false};
std::atomic<size_t> cachedCount{0};

GestureEngine::GestureEntry entries[GestureEngine::kMaxGestures]{};
char labelCache[GestureEngine::kMaxGestures][GestureEngine::kGestureNameMaxBytes + 1]{};
size_t entryCount = 0;
float acceptThresh = GestureEngine::kDefaultAcceptThreshold;
float marginThresh = GestureEngine::kDefaultMarginThreshold;

void syncLabelsLocked() {
    for (size_t i = 0; i < entryCount && i < GestureEngine::kMaxGestures; ++i) {
        strlcpy(labelCache[i], entries[i].name, sizeof(labelCache[i]));
    }
    for (size_t i = entryCount; i < GestureEngine::kMaxGestures; ++i) {
        labelCache[i][0] = '\0';
    }
    cachedCount.store(entryCount);
}

void seedDefaultsLocked() {
    memset(entries, 0, sizeof(entries));
    entryCount = GestureEngine::kGestureDefaultCount;
    acceptThresh = GestureEngine::kDefaultAcceptThreshold;
    marginThresh = GestureEngine::kDefaultMarginThreshold;

    for (size_t i = 0; i < GestureEngine::kGestureDefaultCount; ++i) {
        entries[i].builtinId = static_cast<uint8_t>(i + 1);
        entries[i].sampleCount = 1;
        strlcpy(entries[i].name, GestureEngine::kGestureDefaultNames[i], sizeof(entries[i].name));
        memcpy(entries[i].samples[0],
               GestureEngine::kGestureDefaultSamples[i],
               GestureEngine::kSignatureLen);
    }
    syncLabelsLocked();
}

// Streams MWGL v2 header + entries + IEEE CRC32 to /gestures.tmp, then atomically renames to /gestures.bin.
bool saveLocked() {
    if (!fsReady.load()) return false;
    saving.store(true);

    bool ok = false;
    do {
        File file = LittleFS.open(kTempPath, FILE_WRITE);
        if (!file) break;

        GestureEngine::StorageHeaderV2 hdr{};
        memcpy(hdr.magic, GestureEngine::kStorageMagic, sizeof(hdr.magic));
        hdr.version = GestureEngine::kStorageVersion;
        hdr.count = static_cast<uint16_t>(entryCount);
        hdr.maxSamples = static_cast<uint8_t>(GestureEngine::kMaxSamplesPerGesture);
        hdr.sigLen = static_cast<uint8_t>(GestureEngine::kSignatureLen);
        hdr.reserved = 0;
        hdr.acceptThreshold = acceptThresh;
        hdr.marginThreshold = marginThresh;

        uint32_t crc = 0xFFFFFFFFu;
        const auto *hdrBytes = reinterpret_cast<const uint8_t *>(&hdr);
        if (file.write(hdrBytes, sizeof(hdr)) != sizeof(hdr)) {
            file.close();
            break;
        }
        crc = GestureEngine::crc32Update(crc, hdrBytes, sizeof(hdr));

        bool writeOk = true;
        for (size_t i = 0; i < entryCount; ++i) {
            const auto *entryBytes = reinterpret_cast<const uint8_t *>(&entries[i]);
            if (file.write(entryBytes, sizeof(GestureEngine::GestureEntry)) !=
                sizeof(GestureEngine::GestureEntry)) {
                writeOk = false;
                break;
            }
            crc = GestureEngine::crc32Update(crc, entryBytes, sizeof(GestureEngine::GestureEntry));
        }
        if (!writeOk) {
            file.close();
            break;
        }

        const uint32_t finalCrc = ~crc;
        if (file.write(reinterpret_cast<const uint8_t *>(&finalCrc), sizeof(finalCrc)) !=
            sizeof(finalCrc)) {
            file.close();
            break;
        }
        file.flush();
        file.close();

        if (!LittleFS.rename(kTempPath, kStorePath)) {
            LittleFS.remove(kStorePath);
            if (!LittleFS.rename(kTempPath, kStorePath)) {
                break;
            }
        }
        ok = true;
    } while (false);

    if (!ok) {
        LittleFS.remove(kTempPath);
    }
    saving.store(false);
    return ok;
}

// 2-pass validated load using only ~350 bytes of stack (never mutates entries[] on corrupt file).
bool loadFileLocked(const char *path) {
    if (!fsReady.load() || !LittleFS.exists(path)) return false;

    File file = LittleFS.open(path, FILE_READ);
    if (!file) return false;

    const size_t fileSize = file.size();
    if (fileSize < sizeof(GestureEngine::StorageHeaderV2) + sizeof(uint32_t)) {
        file.close();
        return false;
    }

    GestureEngine::StorageHeaderV2 hdr{};
    if (file.read(reinterpret_cast<uint8_t *>(&hdr), sizeof(hdr)) != sizeof(hdr)) {
        file.close();
        return false;
    }

    if (memcmp(hdr.magic, GestureEngine::kStorageMagic, sizeof(hdr.magic)) != 0 ||
        hdr.version != GestureEngine::kStorageVersion ||
        hdr.maxSamples != GestureEngine::kMaxSamplesPerGesture ||
        hdr.sigLen != GestureEngine::kSignatureLen ||
        hdr.count == 0 || hdr.count > GestureEngine::kMaxGestures ||
        !GestureEngine::isValidThresholds(hdr.acceptThreshold, hdr.marginThreshold) ||
        fileSize != GestureEngine::serializedSize(hdr.count)) {
        file.close();
        return false;
    }

    // Pass 1: validate every entry and compute IEEE CRC32 without touching live entries[].
    uint32_t crc = GestureEngine::crc32Update(
        0xFFFFFFFFu, reinterpret_cast<const uint8_t *>(&hdr), sizeof(hdr));
    GestureEngine::GestureEntry tmp{};
    for (size_t i = 0; i < hdr.count; ++i) {
        if (file.read(reinterpret_cast<uint8_t *>(&tmp), sizeof(tmp)) != sizeof(tmp)) {
            file.close();
            return false;
        }
        if (tmp.sampleCount > GestureEngine::kMaxSamplesPerGesture ||
            !GestureEngine::isValidGestureName(tmp.name)) {
            file.close();
            return false;
        }
        crc = GestureEngine::crc32Update(crc, reinterpret_cast<const uint8_t *>(&tmp), sizeof(tmp));
    }

    uint32_t storedCrc = 0;
    if (file.read(reinterpret_cast<uint8_t *>(&storedCrc), sizeof(storedCrc)) != sizeof(storedCrc)) {
        file.close();
        return false;
    }
    if ((~crc) != storedCrc) {
        file.close();
        return false;
    }

    // Pass 2: CRC verified; load entries into memory.
    if (!file.seek(sizeof(hdr))) {
        file.close();
        return false;
    }
    for (size_t i = 0; i < hdr.count; ++i) {
        if (file.read(reinterpret_cast<uint8_t *>(&entries[i]), sizeof(GestureEngine::GestureEntry)) !=
            sizeof(GestureEngine::GestureEntry)) {
            file.close();
            return false;
        }
    }
    file.close();

    entryCount = hdr.count;
    acceptThresh = hdr.acceptThreshold;
    marginThresh = hdr.marginThreshold;
    syncLabelsLocked();
    return true;
}

bool lock(TickType_t timeout = portMAX_DELAY) {
    return storeMutex && xSemaphoreTake(storeMutex, timeout) == pdTRUE;
}

void unlock() {
    if (storeMutex) xSemaphoreGive(storeMutex);
}

} // namespace

bool init() {
    if (initialized.load()) return true;
    if (!storeMutex) {
        storeMutex = xSemaphoreCreateMutex();
        if (!storeMutex) return false;
    }

    if (!lock()) return false;

    const bool mounted = LittleFS.begin(true, kBasePath, 10, kPartitionLabel);
    fsReady.store(mounted);
    if (!mounted) {
        DualSerial.println("[GestureStore] LittleFS mount failed; using in-memory defaults");
        seedDefaultsLocked();
        initialized.store(true);
        unlock();
        return false;
    }

    if (loadFileLocked(kStorePath)) {
        DualSerial.printf("[GestureStore] Loaded %u gestures (accept=%.1f, margin=%.1f)\n",
                          static_cast<unsigned>(entryCount), acceptThresh, marginThresh);
    } else if (loadFileLocked(kTempPath)) {
        DualSerial.println("[GestureStore] Recovered gestures from temp file");
        saveLocked();
    } else {
        DualSerial.println("[GestureStore] First boot or corrupt store; seeding 13 built-in gestures");
        seedDefaultsLocked();
        saveLocked();
    }

    initialized.store(true);
    unlock();
    return true;
}

bool storageReady() { return fsReady.load(); }
bool busy() { return saving.load(); }

size_t count() { return cachedCount.load(); }

bool getEntry(uint8_t idx, GestureEngine::GestureEntry &out) {
    if (!lock()) return false;
    const bool ok = idx < entryCount;
    if (ok) out = entries[idx];
    unlock();
    return ok;
}

size_t snapshotAll(GestureEngine::GestureEntry *out,
                   size_t maxEntries,
                   float &outAcceptThreshold,
                   float &outMarginThreshold) {
    if (!lock()) return 0;
    const size_t n = (entryCount < maxEntries) ? entryCount : maxEntries;
    if (out && n > 0) {
        memcpy(out, entries, n * sizeof(GestureEngine::GestureEntry));
    }
    outAcceptThreshold = acceptThresh;
    outMarginThreshold = marginThresh;
    unlock();
    return n;
}

const char *label(int idx) {
    const size_t n = cachedCount.load();
    if (idx < 0 || static_cast<size_t>(idx) >= n || idx >= static_cast<int>(GestureEngine::kMaxGestures)) {
        return "";
    }
    return labelCache[idx];
}

float acceptThreshold() {
    if (!lock()) return GestureEngine::kDefaultAcceptThreshold;
    const float v = acceptThresh;
    unlock();
    return v;
}

float marginThreshold() {
    if (!lock()) return GestureEngine::kDefaultMarginThreshold;
    const float v = marginThresh;
    unlock();
    return v;
}

bool setThresholds(float newAccept, float newMargin) {
    if (!GestureEngine::isValidThresholds(newAccept, newMargin)) return false;
    if (!lock()) return false;
    const float prevAccept = acceptThresh;
    const float prevMargin = marginThresh;
    acceptThresh = newAccept;
    marginThresh = newMargin;
    const bool saved = !fsReady.load() || saveLocked();
    if (!saved) {
        acceptThresh = prevAccept;
        marginThresh = prevMargin;
    }
    unlock();
    return saved;
}

int create(const char *name) {
    if (!GestureEngine::isValidGestureName(name)) return -1;
    if (!lock()) return -1;
    if (entryCount >= GestureEngine::kMaxGestures) {
        unlock();
        return -1;
    }
    const size_t idx = entryCount;
    memset(&entries[idx], 0, sizeof(entries[idx]));
    entries[idx].builtinId = 0;
    entries[idx].sampleCount = 0;
    strlcpy(entries[idx].name, name, sizeof(entries[idx].name));
    ++entryCount;
    const bool saved = !fsReady.load() || saveLocked();
    if (!saved) {
        --entryCount;
        memset(&entries[idx], 0, sizeof(entries[idx]));
        unlock();
        return -1;
    }
    syncLabelsLocked();
    unlock();
    return static_cast<int>(idx);
}

bool remove(uint8_t idx) {
    if (!lock()) return false;
    if (entryCount <= 1 || idx >= entryCount) {
        unlock();
        return false;
    }
    GestureEngine::GestureEntry removed = entries[idx];
    for (size_t i = idx; i + 1 < entryCount; ++i) {
        entries[i] = entries[i + 1];
    }
    --entryCount;
    memset(&entries[entryCount], 0, sizeof(entries[entryCount]));
    const bool saved = !fsReady.load() || saveLocked();
    if (!saved) {
        for (size_t i = entryCount; i > idx; --i) {
            entries[i] = entries[i - 1];
        }
        entries[idx] = removed;
        ++entryCount;
        unlock();
        return false;
    }
    syncLabelsLocked();
    unlock();
    return true;
}

bool rename(uint8_t idx, const char *name) {
    if (!GestureEngine::isValidGestureName(name)) return false;
    if (!lock()) return false;
    if (idx >= entryCount) {
        unlock();
        return false;
    }
    char prevName[GestureEngine::kGestureNameMaxBytes + 1];
    strlcpy(prevName, entries[idx].name, sizeof(prevName));
    strlcpy(entries[idx].name, name, sizeof(entries[idx].name));
    const bool saved = !fsReady.load() || saveLocked();
    if (!saved) {
        strlcpy(entries[idx].name, prevName, sizeof(entries[idx].name));
        unlock();
        return false;
    }
    syncLabelsLocked();
    unlock();
    return true;
}

bool setSamples(uint8_t idx,
                const uint8_t sigs[][GestureEngine::kSignatureLen],
                uint8_t sampleCount,
                bool appendMode) {
    if (!sigs || sampleCount == 0 || sampleCount > GestureEngine::kMaxSamplesPerGesture) {
        return false;
    }
    if (!lock()) return false;
    if (idx >= entryCount) {
        unlock();
        return false;
    }

    GestureEngine::GestureEntry backup = entries[idx];
    if (appendMode) {
        uint8_t cur = entries[idx].sampleCount;
        if (cur >= GestureEngine::kMaxSamplesPerGesture) {
            unlock();
            return false;
        }
        for (uint8_t i = 0; i < sampleCount && cur < GestureEngine::kMaxSamplesPerGesture; ++i) {
            memcpy(entries[idx].samples[cur++], sigs[i], GestureEngine::kSignatureLen);
        }
        entries[idx].sampleCount = cur;
    } else {
        for (uint8_t i = 0; i < sampleCount; ++i) {
            memcpy(entries[idx].samples[i], sigs[i], GestureEngine::kSignatureLen);
        }
        entries[idx].sampleCount = sampleCount;
    }

    const bool saved = !fsReady.load() || saveLocked();
    if (!saved) {
        entries[idx] = backup;
        unlock();
        return false;
    }
    unlock();
    return true;
}

bool deleteSample(uint8_t idx, uint8_t sampleIdx) {
    if (!lock()) return false;
    if (idx >= entryCount || sampleIdx >= entries[idx].sampleCount) {
        unlock();
        return false;
    }
    GestureEngine::GestureEntry backup = entries[idx];
    const uint8_t sc = entries[idx].sampleCount;
    for (uint8_t s = sampleIdx; s + 1 < sc; ++s) {
        memcpy(entries[idx].samples[s], entries[idx].samples[s + 1], GestureEngine::kSignatureLen);
    }
    entries[idx].sampleCount = static_cast<uint8_t>(sc - 1);
    memset(entries[idx].samples[entries[idx].sampleCount], 0, GestureEngine::kSignatureLen);

    const bool saved = !fsReady.load() || saveLocked();
    if (!saved) {
        entries[idx] = backup;
        unlock();
        return false;
    }
    unlock();
    return true;
}

bool resetDefaults() {
    if (!lock()) return false;
    seedDefaultsLocked();
    const bool saved = !fsReady.load() || saveLocked();
    unlock();
    return saved;
}

GestureEngine::MatchResult match(const uint8_t query[GestureEngine::kSignatureLen]) {
    GestureEngine::MatchResult res;
    if (!lock()) return res;
    res = GestureEngine::matchAll(entries, entryCount, query, acceptThresh, marginThresh);
    unlock();
    return res;
}

bool checkTemplateConflict(uint8_t excludeGesture,
                           const uint8_t sig[GestureEngine::kSignatureLen],
                           uint8_t &conflictGesture,
                           float &conflictScore) {
    if (!lock()) {
        conflictGesture = 0;
        conflictScore = -1.0f;
        return false;
    }
    const bool conflict = GestureEngine::checkTemplateConflict(
        entries, entryCount, excludeGesture, sig, conflictGesture, conflictScore);
    unlock();
    return conflict;
}

} // namespace GestureStore
