#pragma once
#include <functional>
#include <memory>
#include <string>

struct lua_State;
namespace Moho {
class FrontendSkirmish;
class LocalReplay;
class SessionLaunchQueue;
class UIDialog;
struct MauiEvent;
namespace ui { struct Element;struct ListBox;class Scene;class SceneRuntime; }

// PC campaign and skirmish slots in the player's private working directory. The controller
// uses the original manager and dialog scenes. It never accesses a profile
// directory and never deletes or replaces an existing file. Keep the owner
// alive through frontend shutdown, and close it before releasing the world.
class LocalSaveMenus {
    struct Data;
    std::unique_ptr<Data> data;
public:
    // The backend must publish the finished .sav without replacing a file.
    using Write=std::function<bool(const std::string& filename,std::string& error)>;

    // Accept a save only when its owner has retained the decoded launch.
    // The owner can then leave the current world without reopening the slot.
    using Read=std::function<bool(const std::string& filename)>;
    void SetSkirmishReader(Read);
    void SetCampaignReader(Read);
    LocalSaveMenus(ui::SceneRuntime&,lua_State*,SessionLaunchQueue&,UIDialog* shared=nullptr);
    ~LocalSaveMenus();
    LocalSaveMenus(const LocalSaveMenus&)=delete;
    LocalSaveMenus& operator=(const LocalSaveMenus&)=delete;

    void Bind(FrontendSkirmish&);
    // Opt into the title's read-only replay browser after Bind(). Both
    // menus use the same dialog and the stock manager button aliases.
    // Let the player inspect the decoded launch with the mounted game
    // files before the selection dismisses the browser.
    using ReplayCheck=std::function<bool(const LocalReplay&)>;
    void BindReplays(FrontendSkirmish&,ReplayCheck={});
    std::unique_ptr<LocalReplay> TakeReplay();
    bool OpenSave(Write,bool campaign=false);
    bool OpenLoad(bool campaign=false,bool dlc=false);
    bool ContinueCampaign();
    void Close();
    bool Visible() const;
    ui::Scene* Current() const;
    UIDialog& Dialog() const;
    ui::ListBox* List(const ui::Element&);
    bool Dispatch(ui::Element&,const MauiEvent&);

    const std::string& LastError() const;
    const std::string& LastSaved() const;
    // Release the current frame receiver and simulation after a successful
    // selection, then start the replacement session with this plain name.
    std::string TakeLoad();
};
} // namespace Moho
