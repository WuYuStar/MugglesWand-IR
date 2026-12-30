#pragma once
#include "GestureTemplate.h"

struct GestureDecision {
    int gesture = -1;
    float score = -1.0f;
    float secondBestScore = -1.0f;
    float margin = 100.0f;
    bool accepted = false;
    GestureEngine::RejectReason rejectReason = GestureEngine::RejectReason::NoTemplates;
};

inline GestureDecision toGestureDecision(const GestureEngine::MatchResult &result) {
    GestureDecision d;
    d.gesture = result.hasCandidate ? static_cast<int>(result.gestureIdx) : -1;
    d.score = result.score;
    d.secondBestScore = result.secondBestScore;
    d.margin = result.margin;
    d.accepted = result.matched;
    d.rejectReason = result.rejectReason;
    return d;
}
