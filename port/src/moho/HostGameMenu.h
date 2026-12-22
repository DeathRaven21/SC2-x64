#pragma once
#include "FrontendMenuHost.h"
#include "FrontendSessionArgs.h"
#include "UIDialog.h"
#include <mutex>

namespace Moho {
enum class HostGameAction { Request,Cancel,Edit,TogglePrivate,Focus,Character };

struct HostGameMenuHost : FrontendMenuHost<HostGameAction> {
    bool catalogReady=false;
    const bool* dlcEnabled=nullptr;
    std::function<std::string()> displayName;
    std::function<ui::Element*()> keyboardFocus;
    std::function<void(ui::Element&)> acquire,release,selectAll,editChanged,refreshToggle;
    std::function<bool(ui::Element&,const MauiEvent&)> controlEvent;
    std::function<void(bool,bool)> loadSetup;
    std::function<bool(const FrontendSessionArgs&,int)> openSession;
    std::function<void(const DialogRequest&)> dialog;
    std::function<void()> closeDialog,cancelHost,startHost,cancelSession;
    std::function<void(bool,int,int,const FrontendSessionArgs&)> skirmish;
    int* sessionResult=nullptr;                                               // 0x18f609c
    std::recursive_mutex* sessionMutex=nullptr;                                // 0x18f60a0
};

class HostGameMenu {
public:
    explicit HostGameMenu(HostGameMenuHost& owner) : host(owner) {}            // 0xc5b260
    ~HostGameMenu()=default;                                                  // 0xc5b2c0
    void Initialize();                                                         // 0xc5b300
    void Activate(bool);                                                       // 0xc5b680
    void Shutdown();                                                           // 0xc5bc20
    void Update();                                                             // 0xc5b8b0
    void RequireKey();                                                        // 0xc5bc00
    void Request();                                                            // 0xc5bc60
    void TogglePrivate();                                                     // 0xc5bf30
    bool Dispatch(HostGameAction,ui::Element&,const MauiEvent&);

    ui::Scene* menu=nullptr;
    bool pending=false,active=false,initialized=false;
    FrontendSessionArgs settings;
private:
    HostGameMenuHost& host;
    ui::Element *buttons=nullptr,*submit=nullptr,*cancel=nullptr;
    ui::Element *title=nullptr,*key=nullptr,*description=nullptr;
    ui::Element *lock=nullptr,*lockMark=nullptr,*privacyGroup=nullptr,*privacy=nullptr,*privacyMark=nullptr;
    void Text(ui::Element*,const std::string&);
    void Check(ui::Element*,bool);
    void FocusTitle();
    void ValidateTitle();                                                      // 0xc5ba70
    void ValidateKey();                                                        // 0xc5bb50
    void Prompt(bool);
};
} // namespace Moho
