#include "stock_frontend_native.h"
#include "GameDisplaySetup.h"
#include "GameDisplayCommands.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* name:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(name,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Test : stockfrontend::Context {
    GameDisplayHost output;
    GameDisplayHost::Context active;
    GameWindowsHost windows;
    GameDisplaySetup boot{windows};
    Console console;
    GameDisplayCommands commands{console,boot};
    Test() {
        EnsureUserProfile(L,"Default");
        console.Register(L);
        output.user=L;
        output.context=[this]() -> const GameDisplayHost::Context& { return active; };
        output.reset=[this](const auto& next) { active=next; };
        windows.primary.display=&output;
        windows.primary.prefs=&prefs;
        boot.create=[this](const std::string&,bool,WindowPoint,auto& requested) {
            active=requested;
            active.vertexProfile=4;active.pixelProfile=9;
            active.heads.front().samples={{2,0,"2x"},{4,3,"4x"}};
            return true;
        };
        boot.settings.modes=[](unsigned head,auto& modes) {
            modes={{800,600,60},{1920,1080,60},{1920,1080,60},{1920,1080,75},{1280+head,800,60}};
        };
        boot.settings.adapterClass=[] { return 2u; };
        boot.settings.maxAnisotropy=[] { return 8u; };
    }
    void Run() {
        const char* safe[]{"app","/safe"};
        Require(boot.Initialize(CommandLine(2,safe)),"safe display");
        Script(R"lua(
local logic=import('/lua/ui/options/optionslogic.lua')
local function item(name,count,default)
    local row=assert(logic.FindOptionItem(name),name)
    assert(row.default==default,name..' default '..tostring(row.default))
    local states=assert(row.custom.states,name)
    assert(table.getn(states)==count,name..' count '..table.getn(states))
    return states
end
local first=item('primary_adapter',4,'1024,768,60')
assert(first[1].key=='windowed' and first[2].key=='1920,1080,60')
assert(first[3].text=='1920x1080(75)' and first[4].key=='1280,800,60')
assert(item('secondary_adapter',4,'disabled')[4].key=='1281,800,60')
assert(item('fidelity_presets',5,2)[4].key==3)
item('fidelity',3,1)
item('shadow_quality',4,1)
assert(item('antialiasing',3,0)[3].key==131)
item('water_fidelity',3,2)
assert(item('anisotropic_filtering',4,1)[4].key==8)
ConExecute('SC_SecondaryAdapter true')
assert(item('secondary_adapter',1,'disabled')[1].key=='disabled')
ConExecute('SC_SecondaryAdapter false')
assert(item('secondary_adapter',4,'disabled')[3].key=='1920,1080,75')
ConExecute('SC_PrimaryAdapter 1920,1080,75')
ConExecute('SC_VerticalSync 1')
)lua");
        auto& head=active.heads.front();
        Require(active.vsync && head.fullscreen && head.mode.width==1920 && head.mode.height==1080 &&
                head.mode.refresh==75,"scripted display reset");
        prefs.WriteInt("Windows.Main.Previous.width",1320);
        prefs.WriteInt("Windows.Main.Previous.height",790);
        Script("ConExecute('SC_PrimaryAdapter windowed')");
        Require(!active.heads.front().fullscreen && active.heads.front().mode.width==1320 &&
                active.heads.front().mode.height==790,"windowed display size");
        const char* windowed[]{"app","/windowed","1920","1080"};
        Require(boot.Initialize(CommandLine(4,windowed)),"windowed display");
        Script(R"lua(
local logic=import('/lua/ui/options/optionslogic.lua')
for _,name in ipairs({'primary_adapter','secondary_adapter'}) do
    local row=logic.FindOptionItem(name)
    assert(row.default=='overridden',name..' override default '..tostring(row.default))
    assert(table.getn(row.custom.states)==1,name..' override count '..table.getn(row.custom.states))
    assert(row.custom.states[1].key=='overridden',name..' override key')
end
)lua");
        Require(!lua_gettop(L) && !prefs.HasFile(),"clean private VM");
    }
};
} // namespace
int main() {
    try {
        Mount mount;
        Test test;
        test.Run();
        std::puts("stockdisplaysettings passed");
        return 0;
    } catch (const std::exception& err) {
        std::fprintf(stderr,"stockdisplaysettings: %s\n",err.what());
        return 1;
    }
}
