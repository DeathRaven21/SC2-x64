// Test local skirmish confirmations without a window or a system Recycle Bin.
// Run in an empty private folder with the PC gamedata directory as argv[1].
#include "stock_local_files.h"
#include "LaunchInfo.h"
#include "LocalSaveSlots.h"
#include "LuaTransfer.h"
#include "SavedGameWriter.h"
#include "ScriptState.h"
#include "SimReflect.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace {
using namespace Moho;
using stockskirmish::Require;
namespace fs=std::filesystem;
constexpr auto slot="First match.sav";
constexpr auto pc="First match.SC2SkirmishSaveGame";
constexpr auto map="/maps/SC2_MP_001/SC2_MP_001.scmap";

// Native file, header, launch and session records. The simulation record is
// a fixture with only the type tag and a serial number, never a playable save.
void Fixture(const std::string& file,unsigned id,const std::string& caption="Skirmish",bool sim=true,
             const std::string& mods={}) {
    Require(!fs::exists(file) && !fs::exists(file+".NEW"),"fixture collision");
    auto launch=std::make_shared<LaunchInfoNew>();
    launch->mScenarioMods=mods;
    launch->mTeamInfo={"team"};
    SSavedGameHeader h;
    h.mLaunch=launch;
    h.mSessionName=map;
    h.mScenarioInfo="scenario";
    h.mArmies.push_back({"player"});
    h.mFocusArmy=0;
    bool done=false;
    SavedGameWriter writer(file,caption,{},[&](const SimSaveResult& r) { done=r.success; });
    Require(writer.Begin(std::move(h)),"fixture writer");
    auto session=std::make_shared<SSessionSaveData>();
    session->mVersion2=true;
    writer.WriteSession(session,{});
    if (sim) {
        auto& a=writer.Writer();
        a.WriteToken(gpg::kTokenObject);
        a.WriteInt(-1);
        a.WriteString("Sim");
        a.WriteInt(2);
        a.WriteUInt(id);
        a.WriteToken(gpg::kTokenEnd);
    }
    writer.Complete({true,{}});
    Require(done,"fixture writer completion");
}

std::string Bytes(const std::string& file) {
    std::ifstream data(file,std::ios::binary);
    Require(bool(data),"fixture missing");
    return {std::istreambuf_iterator<char>(data),{}};
}

void Modes() {
    using Slots=LocalSaveSlots;
    using List=Slots::List;
    constexpr auto k=Slots::Kind::Skirmish;
    const std::string base="Mode A.sav",premium="Mode B.sav";
    auto encode=[](const char* table) {
        ScriptState vm;
        Require(!vm.Run(std::string("mods=")+table,"@mode"),"fixture mod table");
        lua_getglobal(vm.Get(),"mods");
        return LuaEncode(LuaObject(vm.Get(),-1));
    };
    // Both saves use the same base terrain. Only the launch's official mod
    // should select DLC mode. A mod's arbitrary text is not a selection.
    auto custom=encode("{{location='/mods/test',description='/mods/DLC1'}}");
    auto official=encode("{{uid='33AAE20A-5851-13DB-BABE-BCC324D55691'}}");
    Require(Slots::MatchesMods(encode("{{location='/mods/DLC1'}}"),true) &&
            Slots::MatchesMods(custom,false) && !Slots::MatchesMods(custom,true),"mode identification");
    Fixture(base,10,"Skirmish",true,custom);
    Fixture(premium,11,"Skirmish",true,official);
    const std::string importedBase="Mode B.SC2SkirmishSaveGame",importedDLC="Mode A.SC2SkirmishSaveGameDLC";
    Require(fs::copy_file(base,importedBase) && fs::copy_file(premium,importedDLC),"mode import copies");
    Require(Slots::Resolve("Mode A",k)==base && Slots::Resolve("Mode A",k,true)==importedDLC &&
            Slots::Resolve("Mode B",k)==importedBase && Slots::Resolve("Mode B",k,true)==premium &&
            Slots::Resolve(premium,k).empty() && Slots::Resolve(base,k,true).empty() &&
            Slots::Resolve(importedDLC,k).empty() && Slots::Resolve(importedBase,k,true).empty(),
            "mode-specific exact and bare names");
    Slots slots;
    std::vector<std::string> rows;
    Require(slots.Scan(rows,k,List::Load) && slots.Selected("Mode A",k)==base &&
            slots.Selected("Mode B",k)==importedBase && !slots.Editable("Mode B"),"base load rows");
    Require(slots.Scan(rows,k,List::LoadDLC) && slots.Selected("Mode A",k)==importedDLC &&
            slots.Selected("Mode B",k)==premium && !slots.Editable("Mode A"),"DLC load rows");
    Require(slots.Scan(rows,k,List::Write) && !slots.Available(premium) &&
            slots.Editable("Mode A") && !slots.Editable("Mode B"),"base write rows");
    Require(slots.Scan(rows,k,List::WriteDLC) && !slots.Available(base) &&
            !slots.Editable("Mode A") && slots.Editable("Mode B"),"DLC write rows");
    auto target=slots.Editable("Mode B");
    auto original=Bytes(premium);
    unsigned writes=0;
    std::string error;
    auto wrong=[&](const std::string& tmp,std::string&) {
        ++writes;
        Fixture(tmp,12,"Skirmish",true,custom);
        return true;
    };
    Require(!slots.Replace(target,wrong,error) && writes==1 && Bytes(premium)==original,
            "opposite-mode staged slot published");
    fs::rename(premium,"mode.prior");
    Require(fs::copy_file(base,premium) && !slots.Replace(target,wrong,error) && writes==1 &&
            Bytes(premium)==Bytes(base) && Bytes(importedDLC)==original && Bytes(importedBase)==Bytes(base),
            "opposite-mode stale replacement");
    std::puts("Verified base and DLC mode lists, imports, staged and stale slots");
}

void Recovery() {
    using Slots=LocalSaveSlots;
    for (auto bad:{" name.sav","name .sav","x..sav","a/b.sav","../x.sav","aux.sav","COM1.sav","x:y.sav"})
        Require(!ValidSaveSlot(bad),"invalid slot accepted");
    const std::string name="Recovery test.sav";
    Fixture(name,91);
    auto initial=Bytes(name);
    Slots slots;
    std::vector<std::string> names;
    Require(slots.Scan(names),"scan ownership");
    auto target=slots.Editable("Recovery test");
    Require(target && Slots::Resolve("Recovery test",Slots::Kind::Skirmish)==name,"resolve spaced name");
    std::string error,stage;
    for (bool reported:{false,true}) {
        auto truncated=[&](const std::string& tmp,std::string&) {
            stage=tmp;
            std::ofstream(tmp,std::ios::binary)<<"incomplete";
            return reported;
        };
        Require(!slots.Replace(target,truncated,error) && !stage.empty() && !fs::exists(stage) &&
                Bytes(name)==initial,"discard partial replacement");
    }
    auto interloper=[&](const std::string& tmp,std::string&) {
        stage=tmp;
        Fixture(tmp,92);
        fs::rename(name,"saved before race");
        Fixture(name,93);
        return true;
    };
    Require(!slots.Replace(target,interloper,error) && !fs::exists(stage) && Bytes(name)!=initial &&
            Bytes("saved before race")==initial,"lost identity while staging");
    auto replaced=Bytes(name);
    Require(slots.Scan(names),"rescan ownership");
    auto interrupted=[](const std::wstring& path) {
        fs::rename(path,"interrupted");
        return false;
    };
    Require(!slots.Recycle(slots.Editable("Recovery test"),interrupted) &&
            Bytes(name)==replaced && Bytes("interrupted")==replaced &&
            !fs::exists(name+".writing"),"recover ambiguous shell failure");
    std::ofstream(name+".writing")<<"reserved";
    Require(slots.Scan(names) && !slots.Editable("Recovery test") && Bytes(name)==replaced &&
            Bytes(name+".writing")=="reserved","busy writer not protected");
}

void Changes() {
    SESSION_RegisterSavedGame();
    SIM_RegisterReflection();
    gpg::SER_RunHelpers();
    stockfrontend::Context ctx;
    LocalSaveMenus files(ctx.ui,ctx.L,ctx.launches);
    stockfiles::Controls controls{ctx.ui,ctx.display,files};
    auto click=[&](const char* name) { controls.Click(*files.Current(),name); };
    auto row=[&](const char* name,bool editable) {
        auto& rows=files.List(*files.Current()->Find("lb_manager"))->items;
        auto it=std::find(rows.begin(),rows.end(),name);
        Require(it!=rows.end(),"expected slot missing");
        controls.Click(*files.Current(),"lb_manager",int(it-rows.begin()));
        Require(files.Current()->Find("b_02")->enabled==editable,"delete availability");
    };
    auto answer=[&](const char* key,bool yes) {
        auto& dialog=files.Dialog();
        auto* scene=dialog.Current();
        Require(dialog.IsOpen() && scene && files.Visible(),"missing confirmation");
        auto expected=ctx.ui.scripts.Text(key,"save_load_menu");
        Require(!expected.empty() && expected!=key && scene->Find("t_dialog")->style.text==expected,
                "incorrect confirmation");
        Require(scene->Find("t_1_2")->style.text=="Yes" && scene->Find("t_2_2")->style.text=="No",
                "answer labels");
        controls.Click(*scene,yes?"b_1_2":"b_2_2");
    };
    unsigned writes=0,moves=0;
    bool fail=false;
    auto write=[&](const std::string& name,std::string& message) {
        ++writes;
        Require(ValidSaveSlot(name) && !fs::exists(name),"writer is create-only");
        if (fail) { message="Simulated save failure";return false; }
        Fixture(name,writes,writes>1?map:"Skirmish");
        return true;
    };
    files.SetRecycleBin([&](const std::wstring& path) {
        ++moves;
        Require(path==fs::absolute(slot).native(),"recycle path");
        if (fail) return false;
        fs::rename(path,"recycled");
        return true;
    });
    Require(files.OpenSave(write),"open save");
    controls.WriteName("First match");
    Require(writes==1 && files.LastSaved()==slot && !files.Visible(),"internal space");
    auto first=Bytes(slot);
    Require(files.OpenSave(write),"open overwrite");
    row("First match",true);
    click("b_01");
    Require(writes==1 && Bytes(slot)==first,"unconfirmed write");
    answer("overwrite_save",false);
    Require(writes==1 && Bytes(slot)==first && !files.Dialog().IsOpen(),"cancelled write");
    fail=true;
    click("b_01");
    answer("overwrite_save",true);
    controls.Error();
    Require(writes==2 && Bytes(slot)==first,"failed write");
    fail=false;
    click("b_01");
    answer("overwrite_save",true);
    auto latest=Bytes(slot);
    Require(writes==3 && latest!=first && files.LastSaved()==slot && !files.Visible(),"publish overwrite");

    fs::copy_file(slot,pc);
    Fixture("Mission.sav",7,"SC2_CA_TEST");
    Fixture("Broken.sav",8,"Skirmish",false);
    fs::copy_file(slot,"Linked.sav");
    fs::create_hard_link("Linked.sav","another link");
    Require(files.OpenLoad(),"open load");
    for (auto name:{"First match (PC)","Broken","Linked"}) row(name,false);
    row("First match",true);
    click("b_02");
    Require(!moves && Bytes(slot)==latest,"unconfirmed recycle");
    answer("confirm_delete",false);
    Require(!moves && Bytes(slot)==latest && !files.Dialog().IsOpen(),"cancelled recycle");
    click("b_02");
    fail=true;
    answer("confirm_delete",true);
    controls.Error();
    Require(moves==1 && Bytes(slot)==latest && !fs::exists("First match.sav.writing"),"failed recycle");
    fail=false;
    click("b_02");
    fs::rename(slot,"prior");
    fs::copy_file("prior",slot);
    answer("confirm_delete",true);
    controls.Error();
    Require(moves==1 && Bytes(slot)==latest,"changed file was recycled");
    files.Close();
    Require(files.OpenSave(write),"reopen save");
    row("First match",true);
    click("b_01");
    fs::rename(slot,"second");
    fs::copy_file("prior",slot);
    answer("overwrite_save",true);
    controls.Error();
    Require(writes==3 && Bytes(slot)==latest,"changed file was overwritten");
    files.Close();
    Require(files.OpenSave(write),"open save for delete");
    row("First match",true);
    click("b_02");
    answer("confirm_delete",true);
    Require(moves==2 && !fs::exists(slot) && Bytes("recycled")==latest && Bytes(pc)==latest,
            "recycle selected local row only");
    Require(!files.Current()->Find("b_02")->enabled && files.LastSaved().empty(),"refresh save controls");
    files.Close();
    Require(files.OpenLoad(),"refresh load");
    row("First match",false);
    click("b_01");
    Require(files.TakeLoad()==pc,"same-name PC import remains loadable");
    Require(files.OpenLoad(true),"open campaign");
    row("Mission",false);
    files.Close();
    for (const auto& entry:fs::directory_iterator(".")) {
        auto name=entry.path().filename().string();
        Require(name.find("SC2Pending_")!=0 && entry.path().extension()!=".writing","staging residue");
    }
}
}

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        Require(fs::is_empty("."),"Run in an empty scratch folder");
        auto disk=Moho::DISK_CreateFileSystem({},".");
        for (auto* name:{"lua.scd","loc_US.scd","ui.scd","fonts.scd"})
            disk->AddSearchPath((std::string(argv[1])+"/"+name).c_str(),"/",false);
        Moho::DISK_SetFileSystem(std::move(disk));
        Changes();
        Recovery();
        Modes();
        Moho::DISK_SetFileSystem({});
        std::puts("Verified confirmed local overwrites, recycle, failures, imports and stale selections");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what());
        return 1;
    }
    return 0;
}
