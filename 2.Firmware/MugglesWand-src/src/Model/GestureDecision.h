#pragma once
#include "ModelStore.h"

struct GestureDecision {
    int gesture;
    float score;
    bool accepted;
};

inline GestureDecision decideGesture(const int8_t *scores,int count,float scale,int zero,
                                    GestureDecisionPolicy policy)
{
    int winner=0;
    int second=-128;
    for(int i=1;i<count;++i){
        if(scores[i]>scores[winner]){
            second=scores[winner];
            winner=i;
        }else if(scores[i]>second){
            second=scores[i];
        }
    }
    const int best=scores[winner];
    const float score=(best-zero)*scale;
    bool accepted=score>=policy.minScore;
    if(policy.rejectBackground){
        const int background=scores[count];
        if(background>second)second=background;
        const float runnerUp=(second-zero)*scale;
        accepted=accepted&&best>background&&score-runnerUp>=policy.minMargin;
    }
    return {winner,score,accepted};
}
