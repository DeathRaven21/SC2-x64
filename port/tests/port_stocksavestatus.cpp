// Drive the pause save view without a window, simulation or audio device.
// Pass the path to the PC gamedata directory and run in an empty scratch folder.
#include "stock_frontend_native.h"
#include "LocalSaveView.h"
#include "SavedGameFile.h"
#include "SoundManager.h"
#include "UIListBox.h"
#include <filesystem>
#include <fstream>

namespace {
using namespace Moho;
namespace fs=std::filesystem;

void Check(bool ok,const char* detail) {
    if (!ok) throw std::runtime_error(detail);
}

struct Sheet : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {64,64,1}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Device : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override {
        return std::make_shared<Sheet>();
    }
};
struct Mixer : audio::Mixer {
    audio::Mixer* prior=SoundManager::Get().system;
    std::vector<std::string> cues;
    Mixer() { SoundManager::Get().system=this; }
    ~Mixer() override { SoundManager::Get().system=prior; }
    int GetEvent(const char* name,unsigned,audio::Event*& out) override {
        cues.emplace_back(name);
        out=nullptr;
        return 1;
    }
    audio::Category* FindCategory(const char*) override { return nullptr; }
    int CategoryCount() override { return 0; }
    audio::Category* GetCategory(int) override { return nullptr; }
    audio::Music* GetMusic() override { return nullptr; }
    bool FindReverb(const char*,audio::Reverb&) override { return false; }
    void SetReverb(const audio::Reverb&) override {}
};

void Test() {
    stockfrontend::Context ctx;
    Device device;
    ui::ScenePainter painter(device);
    Check(painter.Initialize(ctx.L),"UI font initialization");
    Mixer mixer;
    ui::LocalSaveView view;
    unsigned presented=0,writes=0,reads=0;
    bool saving=true;
    view.SetStatusFrame([&](bool writing) {
        Check(writing==saving,"wrong status operation");
        auto* text=view.Find("t_dialog");
        Check(view.Visible() && view.DialogOpen() && text && text->visible,"missing status dialog");
        auto expected=ctx.ui.scripts.Text(saving?"saving":"loading","save_load_menu");
        Check(!expected.empty() && expected!="saving" && expected!="loading" &&
              text->style.text==expected && expected.find("<LOC ")==std::string::npos,"status localization");
        auto* ok=view.Find("b_1_1");
        Check(ok && !ok->visible,"status has an OK button");
        if (presented) Check(expected==(saving?"Sichern...":"Laden..."),"translated progress");
        Check(presented==writes+reads,"duplicate status frame");
        ++presented;
    });
    view.Initialize(ctx.L,ctx.launches,device,painter,1280,720);
    auto write=[&](const std::string& path,std::string& error) {
        Check(path=="Save1.sav" && !fs::exists(path),"unexpected save path");
        ++writes;
        Check(view.DialogOpen() && presented==writes,"writer started before presentation");
        if (writes==1) { error="Simulated error";return false; }
        // The slot list reads just the preamble. No serialized game is needed.
        SavedGamePreamble header;
        std::ofstream out(path,std::ios::binary);
        out.write(reinterpret_cast<const char*>(&header),sizeof(header)).put('X');
        return bool(out);
    };
    Check(view.Open(write),"open writer");
    auto* button=view.Find("b_01");
    Check(button!=nullptr,"save button");
    auto rect=button->rect;
    int x=(rect.x0+rect.x1)/2,y=(rect.y0+rect.y1)/2;
    view.Pointer(MET_MouseMotion,x,y);
    view.Pointer(MET_ButtonPress,x,y,1);
    view.Pointer(MET_ButtonRelease,x,y,1);
    Check(mixer.cues.size()==2 && mixer.cues[0].find("Rollover")!=std::string::npos &&
          mixer.cues[1].find("Click")!=std::string::npos,"missing save scene sounds");
    Check(view.DialogOpen() && view.LastError()=="Simulated error","failed writer notice");
    view.Confirm(true);
    auto* edit=view.Find("edit_name");
    Check(view.Visible() && !view.DialogOpen() && edit && edit->style.text=="Save1","retry name");

    // A different translator on retry catches hard-coded English or stale text.
    ctx.Script(R"lua(
        local original=LOC
        function LOC(value,...)
            if type(value)=='string' then
                if string.find(value,'<LOC saving_game>',1,true) then return 'Sichern...' end
                if string.find(value,'<LOC loading_game>',1,true) then return 'Laden...' end
            end
            return original(value,...)
        end
    )lua");
    view.Confirm(true);
    Check(!view.Visible() && view.LastSaved()=="Save1.sav" && writes==2,"save retry");

    saving=false;
    auto read=[&](const std::string& path) {
        ++reads;
        Check(path=="Save1.sav" && view.DialogOpen() && presented==writes+reads,"reader started before presentation");
        return reads==2;
    };
    Check(view.Open({},false,read),"open reader");
    auto* list=view.Rows();
    Check(list && list->Count()==1,"slot list");
    list->selected=0;
    view.Confirm(true);
    Check(view.DialogOpen() && view.TakeLoad().empty(),"invalid save notice");
    view.Confirm(true);
    Check(!view.DialogOpen() && view.Visible() && list->Selected()==0,"retain load selection");
    view.Confirm(true);
    Check(!view.Visible() && view.TakeLoad()=="Save1.sav" && reads==2 && presented==4,"load retry");
}
}

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        Check(fs::is_empty("."),"Run this test in an empty scratch folder");
        auto disk=Moho::DISK_CreateFileSystem({},".");
        for (auto* name:{"lua.scd","loc_US.scd","ui.scd","fonts.scd"})
            disk->AddSearchPath((std::string(argv[1])+"/"+name).c_str(),"/",false);
        Moho::DISK_SetFileSystem(std::move(disk));
        Test();
        Moho::DISK_SetFileSystem({});
        std::puts("Verified pause save/load status, retries and mixer cue requests");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what());
        return 1;
    }
}
