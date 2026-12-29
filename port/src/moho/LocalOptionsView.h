#pragma once
#include "GameDisplay.h"
#include "MauiEvent.h"
#include "LuaObject.h"
#include "UIListBox.h"
#include "UISceneDraw.h"

namespace Moho {
class CUserPrefs;
class FrontendOptions;
namespace ui {
struct GamePauseHost;

// The running local session owns the user VM and preferences. A title
// launch also lends its inactive options owner and display commands.
class LocalOptionsView {
public:
    struct Services {
        lua_State* lua=nullptr;
        CUserPrefs* preferences=nullptr;
        FrontendOptions* retained=nullptr;
        int width=0,height=0;
        ID3DDeviceResources* device=nullptr;
        ScenePainter* painter=nullptr;
        std::function<const GameDisplayHost::Context&()> context;
        const ListBox::Font* listFont=nullptr;
        unsigned maxAnisotropy=1;
    };
    LocalOptionsView();
    ~LocalOptionsView();
    LocalOptionsView(const LocalOptionsView&)=delete;
    LocalOptionsView& operator=(const LocalOptionsView&)=delete;
    // Bind before GameHud::Load so unavailable hosts keep the disabled button.
    void Resize(int width,int height);
    bool Bind(GamePauseHost&,Services);
    bool Visible() const;
    bool StandaloneBindings() const;
    Element* Find(const char*) const;
    Element* Pick(int x,int y) const;
    void Pointer(EMauiEventType,int x,int y,int key=0,int wheel=0);
    bool BarPressed() const;
    void CancelPointer();
    void Character(int code,int x,int y);
    void Escape();
    bool Draw(PrimBatcher&,const ScenePainter::State&,float elapsed);
private:
    struct Data;
    GamePauseHost* pause=nullptr;
    Services services;
    LuaObject previousBindings;
    std::unique_ptr<Data> data;
    void EnsurePanel();
    void Open();
    static int ShowBindings(lua_State*);
};

} // namespace ui
} // namespace Moho
