#pragma once
#include "UICommandGraph.h"
#include "MauiEvent.h"
#include "UserSound.h"
#include <memory>

namespace Moho {
class UICommandDragger {
public:
    UICommandDragger(std::shared_ptr<UICommandGraph>,lua_State*,unsigned id,int key); // 0xa23470
    void Motion(const WorldCursor&,bool controller);                          // 0xa23680, 0xa236e0
    void End(const MauiEvent&,const WorldCursor&);                            // 0xa23740
    void Cancel();                                                             // 0xa23890
    std::function<void()> onPadRelease=[] { CUserSoundManagerImpl::Get().JoystickClick(); };
    int Key() const { return mKey; }
    std::shared_ptr<UICommandGraph> Graph() const { return mGraph; }
private:
    void Sample(const WorldCursor&,bool controller,bool finish);
    std::shared_ptr<UICommandGraph> mGraph;
    lua_State* mLua;
    unsigned mId;
    int mKey;
};
} // namespace Moho
