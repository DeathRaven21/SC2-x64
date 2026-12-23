#pragma once
#include "FrontendMenuHost.h"
#include "MauiEvent.h"
#include "UIListBox.h"

namespace Moho {
enum class SaveLoadAction { Accept,Delete,Close,Select,Analog,Button };
class SaveLoadMenu;

struct SaveLoadMenuHost : FrontendMenuHost<SaveLoadAction> {
    bool* transitioning=nullptr;
    std::function<ui::Element*()> focused;
    std::function<void(ui::Scene*)> raise;
    std::function<void(ui::Element&,bool)> editFocus;
    std::function<void(ui::Element&,const std::string&)> setText;
    // Bind these only on a world that permits pause requests.
    std::function<void(bool)> requestPause;
    std::function<void(SaveLoadMenu&)> refreshList;
};

// Both controller and desktop use the save_load_menu alias. The UI owner
// supplies the resolved scene and owns the widgets referenced here.
class SaveLoadMenu {
    friend struct SaveLoadRows;
    friend struct SaveLoadInput;
    friend class SaveLoadManager;
    SaveLoadMenuHost& host;
    ui::Scene* scene=nullptr;
    int mode=0;
    std::string pending;
    ui::Element *previous=nullptr,*selection=nullptr;
    int first=0,total=0;
    std::string name;
    bool active=false,initialized=false,campaign=false;

    void Bind(bool);
    void Label(const char*,const char*);
    void Desktop(bool);
    void Controller(bool);
    void Refresh();
public:
    explicit SaveLoadMenu(SaveLoadMenuHost& services):host(services) {}        // 0xc8c390
    ~SaveLoadMenu()=default;                                                  // 0xc8c420
    ui::Element* Selection() const { return selection; }                       // 0xc8c330
    void SetFirst(int value) { first=value; }                                 // 0xc8c340
    int First() const { return first; }                                        // 0xc8c350
    int Total() const { return total; }                                        // 0xc8c360
    ui::Scene* Current() const { return scene; }                               // 0xc8c370
    const std::string& Name() const { return name; }                           // 0xc8c380
    const std::string& Pending() const { return pending; }
    bool Active() const { return active; }
    bool Initialized() const { return initialized; }
    bool Campaign() const { return campaign; }
    int Mode() const { return mode; }
    void Initialize();                                                        // 0xc8c4c0
    void Shutdown();                                                          // 0xc8c640
    void Activate(bool);                                                      // 0xc8c6b0
    void Open(int value,bool story,bool show=true);                           // 0xc8f3f0, 0xc8f410
    void ResetSelection();                                                    // 0xc8f3d0
    void Select(ui::Element*);                                                // 0xc8ff20
    bool HasSelection() const { return selection && selection->userData!=-1; } // 0xc8ff80
    void ResetList();                                                         // 0xc90600
    ui::ListBox list;
};
} // namespace Moho
