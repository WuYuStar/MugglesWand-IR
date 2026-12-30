#pragma once
#include <stddef.h>
#include <stdint.h>

// MugglesWand 7.0 On-Device Gesture Template Engine (pure C++, host-testable)
// - 200-sample (gx, gz) ring buffer -> active run trimming -> trapezoidal 2D integration
//   -> cumulative arc length (>= 10.0) -> 100-point uniform resampling -> 99-byte tangent signature
// - 1D integer Sakoe-Chiba narrow-band DTW (band = 8, < 1 KB stack)
// - Second-best gesture Margin rejection + recording Conflict detection
// - MWGL v2 binary serialization + IEEE 802.3 CRC32
namespace GestureEngine {

constexpr size_t kRingCapacity = 200;           // 200 samples @ 100 Hz = 2.0 s
constexpr size_t kResamplePoints = 100;         // Uniform arc-length resampled points
constexpr size_t kSignatureLen = 99;            // kResamplePoints - 1 quantized tangent angles [0..255]
constexpr int kDtwBand = 8;                     // Sakoe-Chiba half-band width |i - j| <= 8

constexpr float kActiveGyroThreshold = 1.0f;    // |gx| > 1.0 or |gz| > 1.0 rad/s
constexpr size_t kMinRunSamples = 2;            // Minimum contiguous active frames per run
constexpr size_t kMaxMergeGap = 23;             // Max idle gap between active runs to merge (240 ms)
constexpr size_t kMinSegmentSamples = 8;        // Minimum samples after trimming + +/-1 padding
constexpr float kMinArcLength = 10.0f;          // Minimum integrated trajectory arc length

constexpr float kDefaultAcceptThreshold = 80.0f;
constexpr float kMinAcceptThreshold = 50.0f;
constexpr float kMaxAcceptThreshold = 98.0f;

constexpr float kDefaultMarginThreshold = 5.0f;
constexpr float kMinMarginThreshold = 0.0f;
constexpr float kMaxMarginThreshold = 25.0f;

constexpr float kConflictThreshold = 78.0f;

constexpr size_t kMaxGestures = 32;
constexpr size_t kMaxSamplesPerGesture = 3;
constexpr size_t kGestureNameMaxBytes = 24;     // char name[25], UTF-8 NUL-terminated

constexpr char kStorageMagic[4] = {'M', 'W', 'G', 'L'};
constexpr uint16_t kStorageVersion = 2;

struct Sample2D {
    float gx;
    float gz;
};

struct Point2D {
    float x;
    float y;
};

enum class RejectReason : uint8_t {
    None = 0,          // Accepted
    NoTemplates = 1,   // No valid samples available
    LowScore = 2,      // bestScore < acceptThreshold
    LowMargin = 3,     // bestScore >= acceptThreshold, but (bestScore - secondBestScore) < marginThreshold
};

struct MatchResult {
    bool matched = false;
    bool hasCandidate = false;
    uint8_t gestureIdx = 0;
    uint8_t sampleIdx = 0;
    float score = -1.0f;            // Best gesture score [0..100]
    bool hasSecondBest = false;
    uint8_t secondGestureIdx = 0;
    float secondBestScore = -1.0f;  // Best score among all gestures g != gestureIdx (-1 if none)
    float margin = 100.0f;          // hasSecondBest ? (score - secondBestScore) : 100.0f
    RejectReason rejectReason = RejectReason::NoTemplates;
};

#pragma pack(push, 1)
struct GestureEntry {
    uint8_t builtinId;                                        // 1..13 built-in, 0 user-created
    uint8_t sampleCount;                                      // 0..3
    char name[kGestureNameMaxBytes + 1];                      // 25 bytes, UTF-8 NUL-terminated
    uint8_t samples[kMaxSamplesPerGesture][kSignatureLen];    // 3 * 99 = 297 bytes
};

struct StorageHeaderV2 {
    char magic[4];            // "MWGL"
    uint16_t version;         // 2
    uint16_t count;           // 1..32
    uint8_t maxSamples;       // 3
    uint8_t sigLen;           // 99
    uint16_t reserved;        // 0
    float acceptThreshold;    // 50.0 .. 98.0
    float marginThreshold;    // 0.0 .. 25.0
};
#pragma pack(pop)

static_assert(sizeof(GestureEntry) == 324, "GestureEntry must be 324 bytes");
static_assert(sizeof(StorageHeaderV2) == 20, "StorageHeaderV2 must be 20 bytes");

class RingBuffer {
public:
    void reset();
    void push(float gx, float gz);
    size_t count() const { return count_; }
    void get(size_t i, float &gx, float &gz) const;

private:
    Sample2D buf_[kRingCapacity]{};
    size_t head_ = 0;
    size_t count_ = 0;
};

// Validates a non-empty UTF-8 gesture name (1..24 bytes, no ASCII control characters).
bool isValidGestureName(const char *name);

// Validates recognition thresholds.
bool isValidThresholds(float acceptThreshold, float marginThreshold);

// Extracts a 99-byte quantized tangent-angle signature from a RingBuffer or linear sample array.
// Returns false if movement is too short (< 8 samples or integrated arc length < 10.0f).
bool extractSignature(const RingBuffer &ring, uint8_t outSig[kSignatureLen]);
bool extractSignature(const Sample2D *samples, size_t count, uint8_t outSig[kSignatureLen]);

// Decodes a 99-byte tangent-angle signature into 100 aspect-preserving normalized 2D preview points in [-1, 1].
void decodeSignaturePreview(const uint8_t sig[kSignatureLen], Point2D outPts[kResamplePoints]);

// Circular uint8 angular distance in [0, 128].
int32_t circularAngleDiff(uint8_t a, uint8_t b);

// Narrow-band Sakoe-Chiba 1D integer DTW similarity score in [0.0f, 100.0f] (identical == 100.0f).
float compareSignatures(const uint8_t query[kSignatureLen],
                        const uint8_t tmpl[kSignatureLen],
                        int band = kDtwBand);

// Matches query against all gestures with DTW + second-best gesture Margin check.
MatchResult matchAll(const GestureEntry *entries,
                     size_t count,
                     const uint8_t query[kSignatureLen],
                     float acceptThreshold = kDefaultAcceptThreshold,
                     float marginThreshold = kDefaultMarginThreshold,
                     int band = kDtwBand);

// Returns true if any gesture != excludeGesture matches sig with score >= threshold (default 78.0f).
bool checkTemplateConflict(const GestureEntry *entries,
                           size_t count,
                           uint8_t excludeGesture,
                           const uint8_t sig[kSignatureLen],
                           uint8_t &conflictGesture,
                           float &conflictScore,
                           float threshold = kConflictThreshold,
                           int band = kDtwBand);

// Standard IEEE 802.3 CRC32 (polynomial 0xEDB88320).
uint32_t crc32Update(uint32_t crc, const uint8_t *data, size_t len);
uint32_t crc32Ieee(const uint8_t *data, size_t len);

// MWGL v2 binary serialization/deserialization with trailing IEEE CRC32.
size_t serializedSize(size_t count);
size_t serializeStore(const GestureEntry *entries,
                      size_t count,
                      float acceptThreshold,
                      float marginThreshold,
                      uint8_t *outBuf,
                      size_t outCapacity);
bool deserializeStore(const uint8_t *data,
                      size_t len,
                      GestureEntry *outEntries,
                      size_t maxEntries,
                      size_t &outCount,
                      float &outAcceptThreshold,
                      float &outMarginThreshold);

} // namespace GestureEngine
