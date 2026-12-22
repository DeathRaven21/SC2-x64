#pragma once
#include "MauiEvent.h"
#include "UIScene.h"

namespace Moho::ui {
// Radio buttons use the packed Toggle table. The group stores its selected
// index independently of each child's checked flag and layer order.
struct SceneRadio {
    ActionSink actions;
    std::function<bool(Element&,const MauiEvent&)> dispatch;                   // SceneTicks::Dispatch
    std::function<void(Element&,unsigned)> texture;                            // texture slot in Style

    void BindTextures(ID3DDeviceResources*,SceneTextures*);                    // 0xb1f380
    static int Maximum(const Element&);                                        // 0xb1fac0
    static Element* Find(const Element&,int index);                            // 0xb1fb80
    static Element* Selected(const Element&);                                  // 0xb1fb50
    void EnableButton(Element&,bool enabled) const;                             // 0xb1f810
    void Enable(Element& group,bool enabled) const;                             // 0xb1faf0
    void Reset(Element& group) const;                                          // 0xb1fb20
    void Select(Element& button,bool checked,bool notify=true) const;           // 0xb1f4e0
    void SetState(Element&,int state) const;                                   // 0xb1f7f0
    void Refresh(Element&) const;                                              // 0xb1f590,0xb1f680
    void Step(Element& group,bool next) const;                                 // 0xb1f9e0,0xb1fa40
    bool Handle(Element&,const MauiEvent&) const;
private:
    void Send(Element&,const MauiEvent&) const;
    void Changed(Element&,Element&) const;                                     // 0xb1fbb0
    static void Rotate(Element&,int steps);                                    // 0xb1fc40,0xb1fd70
    bool GroupInput(Element&,const MauiEvent&) const;                          // 0xb1f910
    bool ButtonInput(Element&,const MauiEvent&) const;                         // 0xb1f690
};
} // namespace Moho::ui
