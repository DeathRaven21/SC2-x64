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
// uses the original manager and dialog scenes. Only confirmed operations on
// local skirmish slots and replays can change existing files. Keep the owner
// alive through frontend shutdown, and close it before releasing the world.
class LocalSaveMenus {
    struct Data;
    std::unique_ptr<Data> data;
public:
    using StatusFrame=std::function<void(bool saving)>;
    // A writer always publishes a new file. For a confirmed overwrite, the
    // slot backend supplies a staging name and commits the replacement.
    using Write=std::function<bool(const std::string& filename,std::string& error)>;

    // Accept a save only when its owner has retained the decoded launch.
    // The owner can then leave the current world without reopening the slot.
    using Read=std::function<bool(const std::string& filename)>;
    void SetSkirmishReader(Read);
    void SetCampaignReader(Read);
    void SetStatusFrame(StatusFrame present);
    void SetRecycleBin(std::function<bool(const std::wstring&)>);
    LocalSaveMenus(ui::SceneRuntime&,lua_State*,SessionLaunchQueue&,UIDialog* shared=nullptr);
    ~LocalSaveMenus();
    LocalSaveMenus(const LocalSaveMenus&)=delete;
    LocalSaveMenus& operator=(const LocalSaveMenus&)=delete;

    void Bind(FrontendSkirmish&);
    // Opt into the title's local replay browser after Bind(). Both
    // menus use the same dialog and the stock manager button aliases.
    // Let the player inspect the decoded launch with the mounted game
    // files before the selection dismisses the browser.
    using ReplayCheck=std::function<bool(const LocalReplay&)>;
    void BindReplays(FrontendSkirmish&,ReplayCheck={});
    bool ReplaysVisible() const;
    std::unique_ptr<LocalReplay> TakeReplay();
    // Snapshot used to build the active list. A failed selection leaves
    // this mode and the original list in place.
    bool DLC() const;
    bool OpenSave(Write,bool campaign=false,bool dlc=false);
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
