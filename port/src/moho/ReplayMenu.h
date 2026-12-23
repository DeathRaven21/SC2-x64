#pragma once
#include "FrontendMenuHost.h"
#include "MauiEvent.h"
#include "UIListBox.h"

namespace Moho {
enum class ReplayAction { Accept,Delete,Close,Select };

struct ReplayMenuHost : FrontendMenuHost<ReplayAction> {
    // Supply the pause service only for an active, pausable world session.
    std::function<void(bool)> setPaused;
    std::function<void(ui::Element&,bool)> editFocus;
    std::function<void(ui::Element&,const std::string&)> setText;
    std::function<void(ui::ListBox&)> refreshList;
    std::function<void(const std::string&)> saveReplay,loadReplay,deleteReplay;
};

// The replay manager and the save manager use separate instances of
// frontend_manager. They share the four input aliases while visible.
class ReplayMenu {
    friend class ReplayManager;
    ReplayMenuHost& host;
    ui::Scene* scene=nullptr;
    int mode=0;
    std::string pending;
    bool initialized=false;
    void Unbind();
    void Title(const char*,const char*,const char*);
    void Focus(ui::Element*,bool);
public:
    explicit ReplayMenu(ReplayMenuHost& source):host(source) {}                 // 0xc89c90
    ~ReplayMenu()=default;                                                     // 0xc89cf0
    ui::Scene* Current() const { return scene; }                               // 0xc89c50
    void SetMode(int value) { mode=value; }                                    // 0xc89c60
    int Mode() const { return mode; }                                          // 0xc89c70
    const std::string& Pending() const { return pending; }                     // 0xc89c80
    bool Initialized() const { return initialized; }
    void Initialize();                                                         // 0xc89d60
    void Shutdown();                                                           // 0xc89e20
    void Activate(bool);                                                       // 0xc89e70
    void Open(int value,bool show) { SetMode(value);Activate(show); }
    void Request(bool save);                                                   // 0xc8b590, 0xc8b5c0
    bool Dispatch(ReplayAction,const MauiEvent&);
    ui::ListBox list;
};
} // namespace Moho
