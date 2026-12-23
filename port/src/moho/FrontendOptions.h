#pragma once
#include "GameDisplayCommands.h"
#include "OptionsMenu.h"
#include <map>

namespace Moho {
class FrontendSkirmish;
namespace ui { class SceneRuntime; class LocalOptionsView; }

// The user VM borrows the options menu and command registry. Keep both
// alive while its bindings can be called. An unbound display cannot reset
// a renderer or change a window.
class FrontendOptions {
    friend class FrontendSkirmish;
    friend class ui::LocalOptionsView;
    void BindScenes(ui::SceneRuntime&);
    Console& console;
    std::map<const ui::Element*,ui::ListBox*> lists;
    void Initialize();
    void Shutdown();
    void Attach(ui::Scene*);
    void ReadDisplay();
    void Show(bool);
public:
    explicit FrontendOptions(Console&);
    FrontendOptions(const FrontendOptions&)=delete;
    FrontendOptions& operator=(const FrontendOptions&)=delete;
    GameDisplayHost display;
    GameWindowsHost windows;
    GameDisplaySetup setup{windows};
    GameDisplayCommands commands;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    std::function<void(ui::ListBox&)> prepareList;

    ui::ListBox* List(const ui::Element&) const;
    // Close the foremost options control before leaving the enclosing menu.
    bool Escape();
};
} // namespace Moho
