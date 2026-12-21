#include "AnimTree.h"
#include "AnimationManipulator.h"
#include "CommandTaskActions.h"
#include "AnimBlueprint.h"
#include "AnimTexture.h"
#include "RandomStream.h"
#include "ResourceManager.h"
#include "ScaResource.h"
#include "Sim.h"
#include "UnitAnimationMap.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
constexpr char setFrame[]="SetStartFrame",setLooping[]="SetLooping",setPaused[]="SetPaused";
constexpr char enabled[]="true";
const std::string none="None";
}

void CAnimTree::Clear() {
    mCurrent=mCursor=-1;
    mVisited.clear();
    mStates.clear();
    mPlayer.Set(nullptr);
    mMap=nullptr;
    mHost=nullptr;
    // The original clears the override map on transition or destruction.
}

void CAnimTree::Initialize(const RAnimTreeBlueprint& bp,CAnimationManipulator* player,
                           UnitAnimationMap& map,ResourceFactoryHost* host) {
    Clear();
    mPlayer.Set(player);
    mMap=&map;
    mHost=host;
    if (bp.mAnimTreeStates.empty()) return;
    mStates.reserve(bp.mAnimTreeStates.size());
    for (const auto& src:bp.mAnimTreeStates) {
        auto& state=mStates.emplace_back();
        state.mName=src.mStateName.c_str();
        state.mStateID=src.mStateID;
        state.mParent=src.mParentID;
        state.mType=src.mNodeType==EANT_BasicAnim ? EANT_BasicAnim : EANT_Messenger;
        state.mData=src.mNodeData;
        if (state.mType==EANT_Messenger) state.mData={};
        map.Declare(state.mName);
        state.mTransitions.reserve(src.mTransitions.size());
        for (const auto& edge:src.mTransitions)
            state.mTransitions.push_back({edge.mEventName.c_str(),edge.mTargetStateID});
    }
    // 0x7204b0. Each path starts with the root and ends in the state itself.
    for (unsigned i=0;i<mStates.size();++i) {
        auto& path=mStates[i].mPath;
        int ancestor=int(i);
        while (ancestor!=-1) {
            if (!Valid(ancestor) || path.size()==mStates.size()) {
                Clear();
                throw std::invalid_argument("invalid animation state parent chain");
            }
            path.push_back(ancestor);
            if (path.size()>1) mStates[ancestor].mLeaf=false;
            ancestor=mStates[ancestor].mParent;
        }
        std::reverse(path.begin(),path.end());
    }
    // 0x7205d0 starts at the specified index, without entering its ancestors.
    if (Valid(bp.mStartStateID)) {
        Enter(bp.mStartStateID);
        mCurrent=bp.mStartStateID;
    }
}

const std::string& CAnimTree::StateName() const {
    return Valid(mCursor)?mStates[mCursor].mName:none;
}

bool CAnimTree::Dispatch(const char* name,int serial,const char* detail,int value) {
    if (!Valid(mCurrent)) return false;
    auto* player=mPlayer.Get();
    if (name && detail && *detail) {
        if (value>=0 && !std::strcmp(name,setFrame)) {
            mOverrides[detail]=value;
            return true;
        }
        if (!std::strcmp(name,setLooping)) {
            if (player) player->SetLooping(!std::strcmp(detail,enabled));
            return true;
        }
        if (!std::strcmp(name,setPaused)) {
            if (player) player->mPaused=!std::strcmp(detail,enabled);
            return true;
        }
    }
    mEvent=name?name:"";
    mSerial=serial;
    mDetail=detail?detail:"";
    mValue=value;
    // 0x71fee0 offers the event to each handler on the path to the root.
    // A handler's own lookup also walks the parents, starting at mCursor.
    mVisited.clear();
    for (int i=mCurrent;i!=-1;i=mStates[i].mParent) {
        mVisited.push_back(i);
        if (Process(Lookup(mCursor))) return true;
    }
    return false;
}

bool CAnimTree::InState(int state) const {
    if (!Valid(mCurrent)) return false;
    auto& path=mStates[mCurrent].mPath;
    return std::find(path.begin(),path.end(),state)!=path.end();
}

int CAnimTree::Lookup(int state) const {
    if (mEvent=="AnimEnd" && (!mPlayer.Get() || mPlayer.Get()->mSerial!=mSerial)) return -1;
    while (Valid(state)) {
        const auto& current=mStates[state];
        for (const auto& edge:current.mTransitions)
            if (edge.mEventName==mEvent) return edge.mTargetStateID;
        state=current.mParent;
    }
    return -1;
}

void CAnimTree::Exit(int index) {
    mCursor=index;
    if (auto parent=mStates[index].mParent;parent>=0) mStates[parent].mHistory=index;
}

bool CAnimTree::Process(int target) {
    // The animation handler indexes the target before entering the generic
    // machine. Only direct, in-range targets are valid animation edges.
    if (mVisited.empty() || !Valid(target)) return false;
    auto& dest=mStates[target];
    auto& path=dest.mPath;
    // 0x71ffe0. A self transition exits the target as well.
    for (int i:mVisited) Exit(i);
    int last=mVisited.back();
    for (int i=mStates[last].mParent;i!=-1;i=mStates[i].mParent) {
        if (i!=target && std::find(path.begin(),path.end(),i)!=path.end()) break;
        last=i;
        if (i==target) {
            Exit(i);
            break;
        }
        mCursor=i;
        // 0x7200b9 advances the parent before updating its history.
        // Stop before dereferencing the -1 sentinel across disjoint roots.
        int parent=mStates[i].mParent;
        if (parent>=0 && mStates[parent].mParent>=0)
            mStates[mStates[parent].mParent].mHistory=parent;
    }
    auto override=mOverrides.find(dest.mName);
    if (override!=mOverrides.end() && dest.mType==EANT_BasicAnim) dest.mStartFrame=override->second;
    mOverrides.clear();

    // 0x720130 and 0x7203c0. Re-enter an exited common ancestor. For
    // siblings, resume on the first divergent entry in the destination.
    auto from=std::find(path.begin(),path.end(),last);
    if (from==path.end()) {
        auto& prior=mStates[last].mPath;
        auto n=std::min(path.size(),prior.size());
        std::size_t k=0;
        while (k+1<n && path[k]==prior[k]) ++k;
        from=path.begin()+k;
    }
    for (;from!=path.end();++from) Enter(*from);
    // CAnimTree initializes every default-child field to -1. The 32-bit
    // generic machine would spin if a branch is requested without a child.
    mCurrent=mCursor=target;
    return true;
}

void CAnimTree::Enter(int index) {
    mCursor=index;
    auto& state=mStates[index];
    if (state.mType!=EANT_BasicAnim) return;
    auto* player=mPlayer.Get();
    auto* random=player && player->mSim && player->mSim->mRandom ?
                  &player->mSim->mRandom->mTwister : nullptr;
    auto* raw=mMap->Select(state.mName,random);
    if (!raw) return;
    auto frame=state.mStartFrame;
    state.mStartFrame=-1;
    if (!player) return;
    auto* host=mHost;
    if (!host) host=&ResourceManager::Get();
    auto sca=GetScaResource(*host,raw->mScaName.c_str());
    if (!sca || !(sca->Header().duration>0) || !sca->Header().frames) return;
    auto& data=state.mData;
    const auto duration=sca->Header().duration;
    const auto frames=sca->Header().frames;
    auto time=duration;
    if (frame>=0) time=(float(frame)*duration)/float(frames);
    else if (data.mRandomStartFrame) {
        if (!random) throw std::logic_error("random animation start requires a simulation stream");
        time=FloatModulo(float(AnimRandomBelow(*random,frames))*duration/float(frames),duration);
    } else if (data.mStartAtFrame!=-1) {
        time=FloatModulo(float(data.mStartAtFrame)*duration/float(frames),duration);
    }
    player->Play(data.mLooping,data.mScaleByMovementSpeed,&raw->mEvents,
                 raw->mBlueprintId.c_str(),raw->mBlendInTime,std::move(sca));
    player->SetTime(time);
    player->SetRate(raw->mPlaybackSpeed);
    player->mByDirection=data.mPlaybackWithMovementDir;
}

bool CommandTaskActions::CostumeAnimation(CAnimTree& tree,const char* name,int serial,const char* detail,int value) {
    return tree.Dispatch(name,serial,detail,value);
}
} // namespace Moho
