#include "GestureTemplate.h"
#include <math.h>
#include <string.h>

namespace GestureEngine {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kTwoPi = 6.2831855f;
constexpr float kRadToU8 = 256.0f / kTwoPi; // 40.743664f

struct SegmentTracker {
    bool valid = false;
    size_t start = 0;
    size_t lastRunEnd = 0;
    size_t end = 0;

    void addRun(size_t runStart, size_t runEnd) {
        if (!valid) {
            start = runStart;
            valid = true;
        } else if ((runStart - 1) - lastRunEnd > kMaxMergeGap) {
            // Idle gap > 23 frames: discard older cluster and keep only the latest gesture.
            start = runStart;
        }
        lastRunEnd = runEnd;
        end = runEnd;
    }
};

template <typename Getter>
bool extractSignatureImpl(size_t n, Getter getSample, uint8_t outSig[kSignatureLen]) {
    if (!outSig || n < kMinSegmentSamples) return false;
    if (n > kRingCapacity) n = kRingCapacity;

    // 1. Scan active runs where |gx| > 1.0 or |gz| > 1.0, runLen >= 2, merge gap <= 23.
    SegmentTracker seg;
    bool inRun = false;
    size_t runStart = 0;
    size_t runLen = 0;

    for (size_t i = 0; i < n; ++i) {
        float gx = 0.0f, gz = 0.0f;
        getSample(i, gx, gz);
        if (!isfinite(gx) || !isfinite(gz)) return false;
        const bool active = (fabsf(gx) > kActiveGyroThreshold) || (fabsf(gz) > kActiveGyroThreshold);
        if (active) {
            if (!inRun) {
                runStart = i;
                runLen = 0;
                inRun = true;
            }
            ++runLen;
        } else {
            if (inRun && runLen >= kMinRunSamples) {
                seg.addRun(runStart, i - 1);
            }
            inRun = false;
        }
    }
    if (inRun && runLen >= kMinRunSamples) {
        seg.addRun(runStart, n - 1);
    }
    if (!seg.valid) return false;

    // 2. Pad +/- 1 frame (clamped) and enforce segLen >= 8.
    const size_t segStart = (seg.start > 0) ? (seg.start - 1) : 0;
    const size_t segEnd = (seg.end + 1 < n) ? (seg.end + 1) : (n - 1);
    if (segStart >= segEnd) return false;
    const size_t segLen = segEnd - segStart + 1;
    if (segLen < kMinSegmentSamples) return false;

    // 3. Trapezoidal 2D integration (dt cancels under arc-length resampling).
    float pathX[kRingCapacity];
    float pathY[kRingCapacity];
    float cumDist[kRingCapacity];

    float prevGx = 0.0f, prevGz = 0.0f;
    getSample(segStart, prevGx, prevGz);
    pathX[0] = 0.0f;
    pathY[0] = 0.0f;
    float x = 0.0f, y = 0.0f;

    for (size_t k = 1; k < segLen; ++k) {
        float gx = 0.0f, gz = 0.0f;
        getSample(segStart + k, gx, gz);
        x += (gx + prevGx) * 0.5f;
        y += (gz + prevGz) * 0.5f;
        pathX[k] = x;
        pathY[k] = y;
        prevGx = gx;
        prevGz = gz;
    }

    // 4. Cumulative Euclidean arc length; reject if totalLen < 10.0f.
    cumDist[0] = 0.0f;
    for (size_t k = 1; k < segLen; ++k) {
        const float dx = pathX[k] - pathX[k - 1];
        const float dy = pathY[k] - pathY[k - 1];
        cumDist[k] = cumDist[k - 1] + sqrtf(dx * dx + dy * dy);
    }
    const float totalLen = cumDist[segLen - 1];
    if (!isfinite(totalLen) || totalLen < kMinArcLength) return false;

    // 5. Uniform arc-length resampling to 100 points (step = totalLen / 100.0f, matches V3 defaults).
    float resampledX[kResamplePoints];
    float resampledY[kResamplePoints];
    const float step = totalLen / static_cast<float>(kResamplePoints);

    size_t j = 1;
    for (size_t i = 0; i < kResamplePoints; ++i) {
        const float target = static_cast<float>(i) * step;
        while (j < segLen - 1 && cumDist[j] < target) {
            ++j;
        }
        const float d0 = cumDist[j - 1];
        const float span = cumDist[j] - d0;
        float t = 0.0f;
        if (span > 0.0f) {
            t = (target - d0) / span;
            if (t < 0.0f) t = 0.0f;
            else if (t > 1.0f) t = 1.0f;
        }
        resampledX[i] = pathX[j - 1] + (pathX[j] - pathX[j - 1]) * t;
        resampledY[i] = pathY[j - 1] + (pathY[j] - pathY[j - 1]) * t;
    }

    // 6. Quantize 99 tangent angles to uint8 [0..255].
    for (size_t i = 0; i < kSignatureLen; ++i) {
        const float dx = resampledX[i + 1] - resampledX[i];
        const float dy = resampledY[i + 1] - resampledY[i];
        const float ang = atan2f(dy, dx);
        const float scaled = (ang + kPi) * kRadToU8;
        outSig[i] = static_cast<uint8_t>(static_cast<int>(scaled) & 0xFF);
    }
    return true;
}

} // namespace

void RingBuffer::reset() {
    head_ = 0;
    count_ = 0;
}

void RingBuffer::push(float gx, float gz) {
    buf_[head_] = {gx, gz};
    head_ = (head_ + 1) % kRingCapacity;
    if (count_ < kRingCapacity) {
        ++count_;
    }
}

void RingBuffer::get(size_t i, float &gx, float &gz) const {
    const size_t idx = (head_ + kRingCapacity - count_ + i) % kRingCapacity;
    gx = buf_[idx].gx;
    gz = buf_[idx].gz;
}

bool isValidGestureName(const char *name) {
    if (!name) return false;
    const char *end = static_cast<const char *>(memchr(name, '\0', kGestureNameMaxBytes + 1));
    if (!end || end == name) return false;
    const auto *p = reinterpret_cast<const unsigned char *>(name);
    const auto *pend = reinterpret_cast<const unsigned char *>(end);
    while (p < pend) {
        if (*p < 0x20 || *p == 0x7F) return false;
        if (*p < 0x80) {
            ++p;
            continue;
        }
        int cont = 0;
        if (*p >= 0xC2 && *p <= 0xDF) cont = 1;
        else if (*p >= 0xE0 && *p <= 0xEF) cont = 2;
        else if (*p >= 0xF0 && *p <= 0xF4) cont = 3;
        else return false;
        if (p + cont >= pend) return false;
        if ((*p == 0xE0 && p[1] < 0xA0) || (*p == 0xED && p[1] >= 0xA0) ||
            (*p == 0xF0 && p[1] < 0x90) || (*p == 0xF4 && p[1] >= 0x90)) {
            return false;
        }
        ++p;
        while (cont--) {
            if ((*p & 0xC0) != 0x80) return false;
            ++p;
        }
    }
    return true;
}

bool isValidThresholds(float acceptThreshold, float marginThreshold) {
    return isfinite(acceptThreshold) && isfinite(marginThreshold) &&
           acceptThreshold >= kMinAcceptThreshold && acceptThreshold <= kMaxAcceptThreshold &&
           marginThreshold >= kMinMarginThreshold && marginThreshold <= kMaxMarginThreshold;
}

bool extractSignature(const RingBuffer &ring, uint8_t outSig[kSignatureLen]) {
    return extractSignatureImpl(
        ring.count(),
        [&ring](size_t i, float &gx, float &gz) { ring.get(i, gx, gz); },
        outSig);
}

bool extractSignature(const Sample2D *samples, size_t count, uint8_t outSig[kSignatureLen]) {
    if (!samples) return false;
    const size_t offset = (count > kRingCapacity) ? (count - kRingCapacity) : 0;
    const size_t n = (count > kRingCapacity) ? kRingCapacity : count;
    return extractSignatureImpl(
        n,
        [samples, offset](size_t i, float &gx, float &gz) {
            gx = samples[offset + i].gx;
            gz = samples[offset + i].gz;
        },
        outSig);
}

void decodeSignaturePreview(const uint8_t sig[kSignatureLen], Point2D outPts[kResamplePoints]) {
    if (!sig || !outPts) return;
    float x = 0.0f, y = 0.0f;
    float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
    outPts[0] = {0.0f, 0.0f};
    constexpr float kU8ToRad = kTwoPi / 256.0f;
    for (size_t i = 0; i < kSignatureLen; ++i) {
        const float ang = static_cast<float>(sig[i]) * kU8ToRad - kPi;
        x += cosf(ang);
        y += sinf(ang);
        outPts[i + 1] = {x, y};
        if (x < minX) minX = x;
        if (x > maxX) maxX = x;
        if (y < minY) minY = y;
        if (y > maxY) maxY = y;
    }
    const float cx = (minX + maxX) * 0.5f;
    const float cy = (minY + maxY) * 0.5f;
    const float spanX = maxX - minX;
    const float spanY = maxY - minY;
    const float span = (spanX > spanY) ? spanX : spanY;
    const float invHalfSpan = (span > 1e-6f) ? (2.0f / span) : 0.0f;
    for (size_t i = 0; i < kResamplePoints; ++i) {
        outPts[i].x = (outPts[i].x - cx) * invHalfSpan;
        outPts[i].y = (outPts[i].y - cy) * invHalfSpan;
    }
}

int32_t circularAngleDiff(uint8_t a, uint8_t b) {
    int32_t d = static_cast<int32_t>(a) - static_cast<int32_t>(b);
    if (d < 0) d = -d;
    if (d > 128) d = 256 - d;
    return d;
}

float compareSignatures(const uint8_t query[kSignatureLen],
                        const uint8_t tmpl[kSignatureLen],
                        int band) {
    if (!query || !tmpl) return 0.0f;
    constexpr int N = static_cast<int>(kSignatureLen);
    if (band < 0) band = 0;
    if (band >= N) band = N - 1;

    constexpr int32_t kInf = 0x3FFFFFFF;
    // Two 100-element int32 rows on stack: 800 bytes (< 1 KB)
    int32_t rowA[kResamplePoints];
    int32_t rowB[kResamplePoints];
    int32_t *prev = rowA;
    int32_t *curr = rowB;

    for (int j = 0; j < N; ++j) prev[j] = kInf;

    for (int i = 0; i < N; ++i) {
        const int jMin = (i - band > 0) ? (i - band) : 0;
        const int jMax = (i + band < N - 1) ? (i + band) : (N - 1);

        if (jMin > 0) curr[jMin - 1] = kInf;
        if (jMax + 1 < N) curr[jMax + 1] = kInf;

        for (int j = jMin; j <= jMax; ++j) {
            const int32_t cost = circularAngleDiff(query[i], tmpl[j]);
            if (i == 0 && j == 0) {
                curr[0] = cost;
            } else {
                int32_t bestPrev = kInf;
                if (i > 0) {
                    if (prev[j] < bestPrev) bestPrev = prev[j];
                    if (j > 0 && prev[j - 1] < bestPrev) bestPrev = prev[j - 1];
                }
                if (j > 0 && curr[j - 1] < bestPrev) bestPrev = curr[j - 1];
                curr[j] = bestPrev + cost;
            }
        }

        int32_t *tmp = prev;
        prev = curr;
        curr = tmp;
    }

    const int32_t dtwCost = prev[N - 1];
    float score = (1.0f - static_cast<float>(dtwCost) / (static_cast<float>(N) * 128.0f)) * 100.0f;
    if (score < 0.0f) score = 0.0f;
    if (score > 100.0f) score = 100.0f;
    return score;
}

MatchResult matchAll(const GestureEntry *entries,
                     size_t count,
                     const uint8_t query[kSignatureLen],
                     float acceptThreshold,
                     float marginThreshold,
                     int band) {
    MatchResult res;
    if (!entries || count == 0 || !query) {
        res.rejectReason = RejectReason::NoTemplates;
        return res;
    }

    for (size_t g = 0; g < count; ++g) {
        const uint8_t sc = entries[g].sampleCount > kMaxSamplesPerGesture
                               ? static_cast<uint8_t>(kMaxSamplesPerGesture)
                               : entries[g].sampleCount;
        if (sc == 0) continue;

        float gestureBest = -1.0f;
        uint8_t gestureBestSample = 0;
        for (uint8_t s = 0; s < sc; ++s) {
            const float score = compareSignatures(query, entries[g].samples[s], band);
            if (score > gestureBest) {
                gestureBest = score;
                gestureBestSample = s;
            }
        }

        if (!res.hasCandidate || gestureBest > res.score) {
            if (res.hasCandidate) {
                res.hasSecondBest = true;
                res.secondGestureIdx = res.gestureIdx;
                res.secondBestScore = res.score;
            }
            res.hasCandidate = true;
            res.gestureIdx = static_cast<uint8_t>(g);
            res.sampleIdx = gestureBestSample;
            res.score = gestureBest;
        } else if (!res.hasSecondBest || gestureBest > res.secondBestScore) {
            res.hasSecondBest = true;
            res.secondGestureIdx = static_cast<uint8_t>(g);
            res.secondBestScore = gestureBest;
        }
    }

    if (!res.hasCandidate) {
        res.rejectReason = RejectReason::NoTemplates;
        return res;
    }

    res.margin = res.hasSecondBest ? (res.score - res.secondBestScore) : 100.0f;
    if (res.score < acceptThreshold) {
        res.matched = false;
        res.rejectReason = RejectReason::LowScore;
    } else if (res.hasSecondBest && (res.score - res.secondBestScore < marginThreshold)) {
        res.matched = false;
        res.rejectReason = RejectReason::LowMargin;
    } else {
        res.matched = true;
        res.rejectReason = RejectReason::None;
    }
    return res;
}

bool checkTemplateConflict(const GestureEntry *entries,
                           size_t count,
                           uint8_t excludeGesture,
                           const uint8_t sig[kSignatureLen],
                           uint8_t &conflictGesture,
                           float &conflictScore,
                           float threshold,
                           int band) {
    conflictGesture = 0;
    conflictScore = -1.0f;
    if (!entries || count == 0 || !sig) return false;

    for (size_t g = 0; g < count; ++g) {
        if (g == excludeGesture) continue;
        const uint8_t sc = entries[g].sampleCount > kMaxSamplesPerGesture
                               ? static_cast<uint8_t>(kMaxSamplesPerGesture)
                               : entries[g].sampleCount;
        for (uint8_t s = 0; s < sc; ++s) {
            const float score = compareSignatures(sig, entries[g].samples[s], band);
            if (score > conflictScore) {
                conflictScore = score;
                conflictGesture = static_cast<uint8_t>(g);
            }
        }
    }
    return conflictScore >= threshold;
}

uint32_t crc32Update(uint32_t crc, const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
        }
    }
    return crc;
}

uint32_t crc32Ieee(const uint8_t *data, size_t len) {
    return ~crc32Update(0xFFFFFFFFu, data, len);
}

size_t serializedSize(size_t count) {
    return sizeof(StorageHeaderV2) + count * sizeof(GestureEntry) + sizeof(uint32_t);
}

size_t serializeStore(const GestureEntry *entries,
                      size_t count,
                      float acceptThreshold,
                      float marginThreshold,
                      uint8_t *outBuf,
                      size_t outCapacity) {
    if (!outBuf || count > kMaxGestures || (count > 0 && !entries)) return 0;
    if (!isValidThresholds(acceptThreshold, marginThreshold)) return 0;
    const size_t total = serializedSize(count);
    if (outCapacity < total) return 0;

    StorageHeaderV2 hdr{};
    memcpy(hdr.magic, kStorageMagic, sizeof(hdr.magic));
    hdr.version = kStorageVersion;
    hdr.count = static_cast<uint16_t>(count);
    hdr.maxSamples = static_cast<uint8_t>(kMaxSamplesPerGesture);
    hdr.sigLen = static_cast<uint8_t>(kSignatureLen);
    hdr.reserved = 0;
    hdr.acceptThreshold = acceptThreshold;
    hdr.marginThreshold = marginThreshold;

    memcpy(outBuf, &hdr, sizeof(hdr));
    if (count > 0) {
        memcpy(outBuf + sizeof(hdr), entries, count * sizeof(GestureEntry));
    }
    const uint32_t crc = crc32Ieee(outBuf, total - sizeof(uint32_t));
    memcpy(outBuf + total - sizeof(uint32_t), &crc, sizeof(crc));
    return total;
}

bool deserializeStore(const uint8_t *data,
                      size_t len,
                      GestureEntry *outEntries,
                      size_t maxEntries,
                      size_t &outCount,
                      float &outAcceptThreshold,
                      float &outMarginThreshold) {
    if (!data || !outEntries || len < sizeof(StorageHeaderV2) + sizeof(uint32_t)) return false;

    StorageHeaderV2 hdr{};
    memcpy(&hdr, data, sizeof(hdr));
    if (memcmp(hdr.magic, kStorageMagic, sizeof(hdr.magic)) != 0) return false;
    if (hdr.version != kStorageVersion) return false;
    if (hdr.maxSamples != kMaxSamplesPerGesture || hdr.sigLen != kSignatureLen) return false;
    if (hdr.count == 0 || hdr.count > kMaxGestures || hdr.count > maxEntries) return false;
    if (!isValidThresholds(hdr.acceptThreshold, hdr.marginThreshold)) return false;

    const size_t expected = serializedSize(hdr.count);
    if (len != expected) return false;

    uint32_t storedCrc = 0;
    memcpy(&storedCrc, data + len - sizeof(uint32_t), sizeof(storedCrc));
    const uint32_t actualCrc = crc32Ieee(data, len - sizeof(uint32_t));
    if (storedCrc != actualCrc) return false;

    const uint8_t *ptr = data + sizeof(StorageHeaderV2);
    for (size_t i = 0; i < hdr.count; ++i) {
        GestureEntry entry{};
        memcpy(&entry, ptr + i * sizeof(GestureEntry), sizeof(GestureEntry));
        if (entry.sampleCount > kMaxSamplesPerGesture) return false;
        if (!isValidGestureName(entry.name)) return false;
    }

    memcpy(outEntries, ptr, hdr.count * sizeof(GestureEntry));
    outCount = hdr.count;
    outAcceptThreshold = hdr.acceptThreshold;
    outMarginThreshold = hdr.marginThreshold;
    return true;
}

} // namespace GestureEngine
