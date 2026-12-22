#pragma once
#include "UISceneRadio.h"

namespace Moho::ui {
struct ResearchNavigation {
    Scene* tree=nullptr;
    Element* focused=nullptr;
    bool controller=false,open=false;
    bool leftDown=false,rightDown=false,dirty=true;
    bool previous=false,next=false,refresh=false;
    SceneRadio radio;
    std::function<void()> close,pause,rebuild,tooltip;
    std::function<void(Element&)> purchase;
    std::function<void(Element*)> focus;
    std::function<void(bool)> switchFaction;

    void LeftDown(bool pressed) { leftDown=pressed; }                           // 0xbf81d0
    bool LeftDown() const { return leftDown; }                                  // 0xbf81e0
    void RightDown(bool pressed) { rightDown=pressed; }                         // 0xbf81f0
    bool RightDown() const { return rightDown; }                                // 0xbf8200
    void Dirty(bool value) { dirty=value; }                                     // 0xbf8210
    bool Dirty() const { return dirty; }                                        // 0xbf8220
    void Previous() { previous=true; }                                          // 0xbf8230
    void Next() { next=true; }                                                  // 0xbf8240
    void Refresh() { refresh=true; }                                            // 0xbf8250
    void Tick();                                                                // 0xbfaac0
    bool Button(Element&,const MauiEvent&);                                     // 0xc02440
    bool Analog(Element&,const MauiEvent&);                                     // 0xc025e0
    bool Faction(bool forward,int key);                                         // 0xc029f0, 0xc02a90
};
} // namespace Moho::ui
