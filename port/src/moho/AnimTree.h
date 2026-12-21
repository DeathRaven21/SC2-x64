#pragma once
#include "AnimTreeBlueprint.h"
#include "ScopedWeakPtr.h"
#include <map>
#include <string>
#include <vector>

namespace Moho {
class CAnimationManipulator;
struct ResourceFactoryHost;
class UnitAnimationMap;

// Unit +0x830. State IDs in transition and parent fields are array indices.
// mStateID is copied metadata and is not used as a lookup key.
class CAnimTree {
public:
    struct State {
        int mStateID=-1,mParent=-1;
        std::string mName;
        EAnimNodeTypes mType=EANT_BasicAnim;
        RAnimTreeBlueprintNodeData mData;
        int mStartFrame=-1;
        std::vector<RAnimTreeBlueprintTransitions> mTransitions;
        std::vector<int> mPath;
        int mHistory=-1;
        bool mLeaf=true;
    };

    CAnimTree()=default;                                                     // 0x71dca0
    CAnimTree(const CAnimTree&)=delete;
    CAnimTree& operator=(const CAnimTree&)=delete;
    ~CAnimTree()=default;                                                    // 0x71dd80
    void Initialize(const RAnimTreeBlueprint&,CAnimationManipulator*,UnitAnimationMap&,
                    ResourceFactoryHost* host=nullptr);                       // 0x71de60
    void Clear();                                                             // 0x71e340
    bool Dispatch(const char* name,int serial=-1,const char* detail=nullptr,int value=-1); // 0x71e470
    const std::string& StateName() const;                                      // 0x71e690
    bool InState(int state) const;                                            // 0x71ffa0
    int Lookup(int state) const;                                              // 0x71e6e0
    bool Process(int target);                                                 // 0x71e7f0

    std::vector<State> mStates;
    ScopedWeakPtr<CAnimationManipulator> mPlayer;
    UnitAnimationMap* mMap=nullptr;
    ResourceFactoryHost* mHost=nullptr;
    std::string mEvent,mDetail;
    int mSerial=-1,mValue=-1;
    std::map<std::string,int> mOverrides;
    int mCurrent=-1,mCursor=-1;
    std::vector<int> mVisited;

private:
    void Enter(int);
    void Exit(int);
    bool Valid(int index) const { return unsigned(index)<mStates.size(); }
};
} // namespace Moho
