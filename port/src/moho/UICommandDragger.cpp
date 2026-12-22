#include "UICommandDragger.h"
#include "STIMap.h"
#include "UserWorldInput.h"
#include "UserFrame.h"
#include "CommandStyles.h"
#include "LuaTable.h"
#include "LuaUtility.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
// 0xa231c0, 0xa23310. Look up the script hook at the time of each event.
void Notify(lua_State* state,const MauiEvent* event,unsigned id) {
    if (!state) return;
    struct Stack {
        lua_State* state;
        int top;
        ~Stack() { lua_settop(state,top); }
    } restore{state,lua_gettop(state)};
    auto module=LuaImport(state,"/lua/ui/game/commandgraph.lua");
    if (!module.Push()) return;
    LuaObject object(state,-1);
    lua_pop(state,1);
    auto callback=LuaRawField(object,event?"OnCommandDragEnd":"OnCommandDragBegin");
    if (!callback.Push()) return;
    if (event) {
        if (!event->ToLua(state).Push()) return;
        lua_pushinteger(state,int(id));
    }
    lua_pcall(state,event?2:0,0,0);
}
} // namespace

UICommandDragger::UICommandDragger(std::shared_ptr<UICommandGraph> graph,lua_State* state,
                                     unsigned id,int key)
    : mGraph(std::move(graph)),mLua(state),mId(id),mKey(key) {
    Notify(mLua,nullptr,mId);
}

void UICommandDragger::Sample(const WorldCursor& cursor,bool controller,bool finish) {
    if (controller && !HasCoordinates(cursor.position)) return;
    mGraph->Move(mId,cursor.position,finish);
}

void UICommandDragger::Motion(const WorldCursor& cursor,bool controller) {
    Sample(cursor,controller,false);
}

void UICommandDragger::End(const MauiEvent& event,const WorldCursor& cursor) {
    const bool pad=event.type==MET_JoystickButtonRelease;
    if (pad && onPadRelease) onPadRelease();
    Sample(cursor,pad,true);
    Notify(mLua,&event,mId);
}

void UICommandDragger::Cancel() { mGraph->Cancel(mId); }

std::shared_ptr<UICommandGraph> UserWorldInput::ActiveGraph() const {
    return mGraph || !mEdit?mGraph:mEdit->Graph();
}

std::shared_ptr<UICommandGraph> UserWorldInput::OpenGraph(const CommandTextures& textures,
        unsigned tick,unsigned hoveredId,CommandGhostResources* resources) {
    // Releasing Shift can drop the viewport's reference mid-drag. Reuse
    // the captured graph if the viewport opens again before button-up.
    if (auto graph=ActiveGraph()) {
        graph->scene=selection.scene;
        mGraph=graph;
    } else {
        auto next=std::make_shared<UICommandGraph>(mOrders,mView,mServices);
        next->scene=selection.scene;
        next->Initialize(textures,tick,hoveredId,resources);
        mOrders.refresh=std::shared_ptr<bool>(next,&next->mDirty);
        mGraph=std::move(next);
    }
    return mGraph;
}

UICommandGraph& UserWorldInput::CommandGraph() {
    auto* frames=mOrders.view.frames;
    return *OpenGraph({},frames?unsigned(frames->tick):0,~0u,nullptr);
}

void UserWorldInput::BeginEdit(const MauiEvent& event,unsigned id) {
    CommandGraph();
    auto drag=std::make_shared<UICommandDragger>(mGraph,mOrders.view.lua,id,event.keyCode);
    bool first=!mDrag && !mBuild && !mEdit;
    RestoreEdit();
    mBuild.reset();
    mDrag.reset();
    mEdit=std::move(drag);
    if (first && selection.capturePointer) selection.capturePointer(true);
}

void UserWorldInput::RestoreEdit() {
    if (!mEdit) return;
    mEdit->Cancel();
    mEdit.reset();
}

void UserWorldInput::CancelEdit() {
    if (!mEdit) return;
    RestoreEdit();
    if (selection.capturePointer) selection.capturePointer(false);
}

bool UserWorldInput::HandleEdit(const MauiEvent& event,const WorldCursor& cursor) {
    auto drag=mEdit;
    if (event.type==MET_MouseMotion) {
        drag->Motion(cursor,mServices.controller);
        return true;
    }
    if ((event.type!=MET_ButtonRelease && event.type!=MET_JoystickButtonRelease) ||
        event.keyCode!=drag->Key()) return false;
    try {
        drag->End(event,cursor);
    } catch (...) {
        if (mEdit==drag) CancelEdit();
        throw;
    }
    if (mEdit==drag) {
        mEdit.reset();
        if (selection.capturePointer) selection.capturePointer(false);
    }
    return true;
}
} // namespace Moho
