#pragma once
#include "../src/moho/UIKeyMap.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/MauiKeyCode.h"

namespace stockplay {
// Isolated window only. Read the installed keyboard layout, verify its real
// command targets, and count delivery without executing destructive orders.
template<class Player>
void CheckPlayerBindings(Player& p) {
    using namespace Moho;
    using stockskirmish::Require;
    auto* L=p.s.L;
    auto& keyboard=UIKeyMap::Get();
    auto& console=Console::Get();
    Require(!IsWindowVisible(p.host.window) && lua_gettop(L)==0,"Hidden keyboard check");
    stockskirmish::Script(L,R"lua(
        local entries,markers={},{}
        for k,v in pairs(import('/lua/keymap/keymapper.lua').GetKeyMappings()) do
            local n=#entries+1
            entries[n]={k,v.action,v.keyRepeat}
            markers[k]={action='SC2_InputSample '..n,keyRepeat=v.keyRepeat}
        end
        __checkKeys=entries
        __checkMarkers=markers
    )lua");
    struct Sample { unsigned key; bool shift,control,alt,repeat; std::string name,action; };
    std::vector<Sample> layout;
    lua_getglobal(L,"__checkKeys");
    const auto count=lua_objlen(L,-1);
    for (unsigned i=1;i<=count;++i) {
        lua_rawgeti(L,-1,int(i));
        const auto entry=lua_gettop(L);
        for (int col=1;col<=3;++col) lua_rawgeti(L,entry,col);
        Require(lua_isstring(L,-3) && lua_isstring(L,-2),"Keyboard entry");
        std::string name=lua_tostring(L,-3),action=lua_tostring(L,-2);
        const auto code=keyboard.Parse(name);
        unsigned key=code&0xff;
        Require(key && keyboard.Format(code)==name,"Keyboard name round trip");
        bool shift=code&0x80000000u,control=code&0x40000000u,alt=code&0x20000000u;
        MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(int(key)),int(key),shift,control,alt};
        Require(keyboard.MatchesAction(event,action.c_str()),"Player key assignment");
        Require(console.Find(action.substr(0,action.find_first_of(" \t")).c_str()),"Registered shortcut command");
        layout.push_back({key,shift,control,alt,bool(lua_toboolean(L,-1)),name,action});
        lua_pop(L,4);
    }
    lua_pop(L,1);
    stockskirmish::Script(L,R"lua(
        IN_ClearKeyMap()
        IN_AddKeyMapTable(__checkMarkers)
        __checkKeys=nil
        __checkMarkers=nil
    )lua");
    std::vector<std::string> hits;
    CConFunc sample(console,"SC2_InputSample","Hidden dispatch check",[&](const ConsoleArgs& args){
        hits.push_back(args.size()==2?args[1]:"?");
    });
    auto post=[&](unsigned key,bool down,bool sys=false,bool repeat=false) {
        UINT msg=sys?(down?WM_SYSKEYDOWN:WM_SYSKEYUP):(down?WM_KEYDOWN:WM_KEYUP);
        p.host.Post(msg,key,1u|(repeat?0x40000000u:0u)|(down?0u:0xc0000000u));
    };
    auto expect=[&](const Sample& s,unsigned n) {
        p.controls.Poll();
        auto value=std::to_string(&s-layout.data()+1);
        if (hits!=std::vector<std::string>(n,value))
            throw std::runtime_error("Key delivery failed for "+s.name);
        hits.clear();
    };
    unsigned repeats=0;
    for (auto& s:layout) {
        if (s.control) post(VK_CONTROL,true);
        if (s.shift) post(VK_SHIFT,true);
        if (s.alt) post(VK_MENU,true,true);
        post(s.key,true,s.alt);
        expect(s,1);
        post(s.key,true,s.alt,true);
        post(s.key,false,s.alt);
        if (s.alt) post(VK_MENU,false,true);
        if (s.shift) post(VK_SHIFT,false);
        if (s.control) post(VK_CONTROL,false);
        expect(s,unsigned(s.repeat));
        repeats+=s.repeat;
    }
    auto key=[&](const char* name)->const Sample& {
        for (auto& s:layout) if (s.name==name) return s;
        throw std::runtime_error(std::string("Missing key ")+name);
    };
    for (unsigned modifier:{VK_SHIFT,VK_CONTROL}) {
        const auto& held=key(modifier==VK_SHIFT?"Shift-A":"Ctrl-A");
        post(modifier,true);
        post(VK_SPACE,true);
        post(VK_SPACE,false);
        post('A',true);post('A',false);
        expect(held,1);
        p.host.Post(WM_MOUSELEAVE);
        post('A',true);post('A',false);
        expect(held,1);
        p.host.Post(WM_KILLFOCUS);
        post('A',true);post('A',false);
        expect(key("A"),1);
        post(modifier,false);
    }
    p.controls.Poll();
    keyboard.Clear();
    keyboard.Load(L);
    for (auto& s:layout) {
        MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(int(s.key)),int(s.key),s.shift,s.control,s.alt};
        Require(keyboard.MatchesAction(event,s.action.c_str()),"Restored keyboard map");
    }
    Require(lua_gettop(L)==0 && !p.host.quit,"Keyboard check state");
    std::printf("Keyboard checked %zu bindings, %u repeats, camera modifiers and focus loss\n",layout.size(),repeats);
}

// The PC exposes split view through two keymapper actions with no default
// shortcuts. Bind them in this hidden session only and route mouse input
// through the window so both the camera and the cursor have to change.
template<class Player>
void CheckSplitViews(Player& p) {
    using namespace Moho;
    using stockskirmish::Require;
    auto& s=p.s;
    auto& main=p.v.controller;
    auto& cameras=CameraList::Get();
    Require(!IsWindowVisible(p.host.window) && !cameras.Find("WorldCamera2") &&
            s.driver.mSelection.Contains(0),"Single view after controller handoff");
    stockskirmish::Script(s.L,R"lua(
        local actions=import('/lua/keymap/keymapper.lua').GetKeyActions()
        IN_AddKeyMapTable({['Ctrl-Shift-F9']=actions.split_screen_enable,
                           ['Ctrl-Shift-F8']=actions.split_screen_disable})
    )lua");
    auto change=[&](int key) {
        p.host.Post(WM_KEYDOWN,VK_CONTROL);
        p.host.Post(WM_KEYDOWN,VK_SHIFT);
        p.host.Post(WM_KEYDOWN,key);
        p.host.Post(WM_KEYUP,key);
        p.host.Post(WM_KEYUP,VK_SHIFT);
        p.host.Post(WM_KEYUP,VK_CONTROL);
        p.controls.Poll();
        Require(s.orders.Selected().empty(),"View change clears the selection");
    };
    change(VK_F9);
    auto* second=cameras.Find("WorldCamera2");
    Require(second && main.TargetDistance()==main.MaxDistance() &&
            second->TargetDistance()==main.TargetDistance(),"Split overview with map zoom limits");
    draw::Point2 origin,size;
    second->GetViewport(origin,size);
    const auto right=MAKELPARAM(int(origin.x+size.x/2),int(height/2));
    Require(origin.x==width/2+3 && origin.x+size.x==width && size.y==height,"Second view bounds");
    main.GetViewport(origin,size);
    Require(!origin.x && size.x==width/2-3 && size.y==height,"First view bounds");
    stockskirmish::Script(s.L,R"lua(
        local p=GetUnitById(0):GetPosition()
        local angle={math.pi,math.pi/2,0}
        GetCamera('WorldCamera'):SnapTo(p,angle,70)
        GetCamera('WorldCamera2'):SnapTo(p,angle,55)
    )lua");
    p.Update(.01);
    p.host.Post(WM_MOUSEMOVE,0,right);
    p.controls.Poll();
    Require(s.input.camera==second,"Right view pointer");
    p.Key('Q');
    p.Update(.01);
    Require(main.TargetDistance()<70 && second->TargetDistance()==55,"Primary camera keyboard zoom");
    p.Render(true);
    p.host.Post(WM_LBUTTONDOWN,MK_LBUTTON,right);
    p.host.Post(WM_LBUTTONUP,0,right);
    p.controls.Poll();
    p.Update(.01);
    Require(s.driver.mSelection.Contains(0),"Right view unit selection");
    change(VK_F8);
    main.GetViewport(origin,size);
    Require(!cameras.Find("WorldCamera2") && s.input.camera==&main && !origin.x &&
            size.x==width && size.y==height && main.TargetDistance()==main.MaxDistance(),
            "Restored single view");
    p.Update(.01);
    p.Render(true);
    UIKeyMap::Get().Clear();
    UIKeyMap::Get().Load(s.L);
    Require(lua_gettop(s.L)==0 && !p.host.quit,"Split view check state");
    std::puts("Split view zoom, mouse selection and single view restore passed");
}

// Exercise the old line-scroll action in isolation from BDF and network
// chat. Send text via WM_CHAR so this check is independent of keyboard layout.
template<class Player>
void CheckChatKeys(Player& p) {
    using namespace Moho;
    using stockskirmish::Require;
    auto* L=p.s.L;
    Require(!IsWindowVisible(p.host.window) && !MAUI_KeyboardFocus(),"Chat check state");
    stockskirmish::Script(L,R"lua(
        local actions=import('/lua/keymap/keymapper.lua').GetKeyActions()
        IN_AddKeyMapTable({F8=actions.chat_line_down,F9=actions.chat_line_up})
    )lua");
    auto key=[&](int vk) {
        p.host.Post(WM_KEYDOWN,vk,1);
        p.host.Post(WM_KEYUP,vk,0xc0000001u);
        p.controls.Poll();
    };
    auto advance=[&] {
        for (int i=0;i<4;++i) p.Update(.025);
    };
    key(VK_F9);
    advance();
    auto* edit=MAUI_KeyboardFocus();
    Require(edit && p.panels.pings.Owns(edit),"Legacy chat receives keyboard focus");
    p.Render(true);
    p.host.Post(WM_CHAR,'a',1);
    p.host.Post(WM_CHAR,'b',1);
    key(VK_LEFT);
    p.host.Post(WM_CHAR,'c',1);
    p.controls.Poll();
    stockskirmish::Script(L,R"lua(
        local ui=import('/lua/ui/game/chat.lua').GUI
        assert(not ui.bg:IsHidden() and ui.chatContainer.top==1)
        assert(ui.chatEdit.edit:GetText()=='acb')
    )lua");
    key(VK_ESCAPE);
    stockskirmish::Script(L,"assert(import('/lua/ui/game/chat.lua').GUI.chatEdit.edit:GetText()=='')");
    key(VK_NEXT);
    advance();
    stockskirmish::Script(L,"assert(import('/lua/ui/game/chat.lua').GUI.bg:IsHidden())");
    key(VK_F8);
    advance();
    Require(MAUI_KeyboardFocus()==edit,"Chat scroll from hidden");
    key(VK_RETURN);
    advance();
    Require(!MAUI_KeyboardFocus() && !p.panels.scores.ChatActive() &&
            GetUserCommandMode(L).name.empty() && !p.host.quit && !lua_gettop(L),"Chat returns focus");
    Require(!p.panels.pings.Hit(640,465),"Chat returns map input");
    UIKeyMap::Get().Clear();
    UIKeyMap::Get().Load(L);
    std::puts("Legacy chat navigation, text editing and focus release passed");
}

// Run last in the isolated controller session. A map drag suspends controller
// polling, so waiting on a joystick timer here would lose the mouse hold.
template<class Player>
void CheckAttackPaint(Player& p) {
    using namespace Moho;
    using stockskirmish::Require;
    using stockskirmish::Script;
    auto& s=p.s;
    Require(p.padFixture && !IsWindowVisible(p.host.window) && !p.controller.Active(),
            "Hidden mouse hold check");
    Script(s.sim.mLua,R"lua(
        for _,x in ipairs({653,687}) do
            assert(CreateUnit('ucb0702',2,x,GetTerrainHeight(x,339),339))
        end
    )lua");
    Script(s.L,R"lua(
        GetCamera('WorldCamera'):SnapTo({669.5,19.3359375,345.5},{math.pi,math.pi/2,0},60)
        SelectUnits({GetUnitById(0)})
    )lua");
    p.controls.Stop();
    for (int i=0;i<4;++i) p.Update(.1);
    auto send=[&](UINT type,WPARAM state,int x,int y) {
        p.host.Post(type,state,MAKELPARAM(x,y));
        p.controls.Poll();
    };
    auto press=[&] {
        send(WM_MOUSEMOVE,0,640,465);
        send(WM_RBUTTONDOWN,MK_RBUTTON,640,465);
    };
    auto wait=[&] {
        // Each Update advances the fixture clock by 8 ms.
        p.padFixture->Step(241);
        p.Update(0);
        Require(!s.input.areaSelection,"No brush at 249 milliseconds");
        p.Update(0);
    };
    auto& brush=p.controls.paint.Brush();
    press();
    wait();
    Require(s.input.areaSelection && brush.AreaMode()==2 && brush.painted.empty() &&
            brush.paint.attackColor==0xffff0000 && brush.paint.radius>11 && brush.paint.radius<12,
            "Right hold on empty ground");
    send(WM_RBUTTONUP,0,640,465);
    p.Update(.1);
    Script(s.L,"assert(table.getn(GetUnitById(0):GetCommandQueue() or {})==0)");
    press();
    p.padFixture->Step(242);
    p.Update(0);
    Require(s.input.areaSelection && brush.AreaMode()==2,"Right hold at 250 milliseconds");
    auto sweep=[&](int x,size_t count) {
        send(WM_MOUSEMOVE,MK_RBUTTON,x,210);
        p.Update(.025);
        Require(s.input.areaSelection && brush.painted.size()==count && s.orders.highlighted.size()==count,
                "Sweep highlights each enemy once");
    };
    sweep(284,1);
    sweep(1020,2);
    sweep(284,2);
    p.CapturePanel(".paint.png");
    Require(p.panels.ranges.renderer.pass>0,"Paint range projection");
    send(WM_RBUTTONUP,0,284,210);
    p.Update(.1);
    Require(!s.input.areaSelection && !brush.AreaMode() && !WorldViewPad::held &&
            s.orders.highlighted.empty(),"Paint release clears highlights");
    Script(s.L,R"lua(
        local q=GetUnitById(0):GetCommandQueue()
        assert(table.getn(q)==2 and q[1].type=='Attack' and q[2].type=='Attack')
        assert(q[1].position[1]==653 and q[2].position[1]==687)
    )lua");
    press();
    send(WM_CANCELMODE,0,0,0);
    wait();
    Require(!s.input.areaSelection && !WorldViewPad::held,"Cancelled right hold");
    press();
    wait();
    Require(s.input.areaSelection,"Brush rearmed after cancellation");
    send(WM_CAPTURECHANGED,0,0,0);
    p.Update(0);
    Require(!s.input.areaSelection && !WorldViewPad::held && !brush.AreaMode() &&
            s.orders.highlighted.empty(),"Lost capture clears an active brush");
    Script(s.L,"assert(table.getn(GetUnitById(0):GetCommandQueue())==2)");
    press();
    send(WM_RBUTTONUP,0,640,465);
    p.Update(.1);
    Script(s.L,"assert(GetUnitById(0):GetCommandQueue()[1].type=='FormMove')");
    Script(s.L,"SelectUnits({GetUnitById(1)})");
    press();
    wait();
    Require(!s.input.areaSelection,"Engineer keeps context action");
    send(WM_RBUTTONUP,0,640,465);
    p.Update(.1);
    Script(s.L,"assert(GetUnitById(1):GetCommandQueue()[1].type=='FormMove')");
    std::puts("Right hold timing, attack sweep, release, cancellation and engineer move passed");
}
} // namespace stockplay
