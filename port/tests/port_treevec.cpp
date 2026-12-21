#include "../src/moho/AnimTreeBlueprint.h"
#include "blueprint_vector.h"

namespace abilityvec {
using namespace Moho;

static void Sample(RAnimTreeBlueprintTransitions& item,U code,bool fill) {
    if (fill) {
        item.mEventName=Label(code,0);
        item.mTargetStateID=int(code);
    }
    Check(item.mEventName==Label(code,0) && item.mTargetStateID==int(code));
}

static void Sample(RAnimTreeBlueprintState& item,U code,bool fill) {
    auto& data=item.mNodeData;
    auto& transitions=item.mTransitions;
    if (fill) {
        item.mStateName=Label(code,1);
        item.mStateID=int(code);
        item.mParentID=~int(code);
        item.mNodeType=EAnimNodeTypes(code%3);
        data.mLooping=code&1;
        data.mScaleByMovementSpeed=code&2;
        data.mPlaybackWithMovementDir=code&4;
        data.mRandomStartFrame=code&8;
        data.mStartAtFrame=int(code+1);
        transitions.resize(code%4);
    }
    Check(item.mStateName==Label(code,1) && item.mStateID==int(code) && item.mParentID==~int(code));
    Check(item.mNodeType==int(code%3) && data.mStartAtFrame==int(code+1));
    Check(data.mLooping==bool(code&1) && data.mScaleByMovementSpeed==bool(code&2));
    Check(data.mPlaybackWithMovementDir==bool(code&4) && data.mRandomStartFrame==bool(code&8));
    Check(transitions.size()==code%4);
    for (unsigned i=0;i<transitions.size();++i) Sample(transitions[i],code+i,fill);
}
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 384;
    ANIMTREE_RegisterReflection();
    Cases<Driver<RAnimTreeBlueprintTransitions,Sample>,2>(n,"treevec64.tmp",0);
    Cases<Driver<RAnimTreeBlueprintState,Sample>,2>(n,"treevec64.tmp",1);
}
