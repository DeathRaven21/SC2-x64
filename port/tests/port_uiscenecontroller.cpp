#include "../src/moho/UISceneManager.h"
#include "../src/moho/SoundManager.h"
#include "mauicontrol_native.h"
#include "uiscenecontroller_fixture.h"

namespace controllers {
using namespace Moho;
struct Music final : audio::Music {
    bool FindCue(const char* text,int&) override { Cue(text);return false; }
    audio::Prompt* Prepare(int) override { std::abort(); }
    bool FindParameter(const char*,int&) override { std::abort(); }
    void SetParameter(int,float) override { std::abort(); }
};
struct Mixer final : audio::Mixer {
    Music music;
    audio::Music* GetMusic() override { return &music; }
    audio::Category* FindCategory(const char*) override { std::abort(); }
    int CategoryCount() override { std::abort(); }
    audio::Category* GetCategory(int) override { std::abort(); }
    bool FindReverb(const char*,audio::Reverb&) override { std::abort(); }
    void SetReverb(const audio::Reverb&) override { std::abort(); }
};
struct Controller final : UISceneController {
    int id=0;
    void Prepare(int i) { id=i;initialized=controllers::Initialized(i); }
    void Initialize() override { Check(!initialized);Trace('+',id);initialized=true; }
    void Shutdown() override { Check(initialized);Trace('-',id);initialized=false; }
    void SetActive(bool value) override { Trace(value?'A':'D',id); }
    void Configure(LuaObject table) override { Trace(table.Type()==LUA_TTABLE?'T':'N',id); }
};
struct Manager : CUISceneManager {
    using CUISceneManager::CUISceneManager;
    bool bubble=false;
    std::uint32_t OnEvent() override {
        if (bubble) { bubble=false; return Unhandled; }
        return CUISceneManager::OnEvent();
    }
};
struct Native final : maui64::State {
    audio::Settings settings;
    Mixer mixer;
    SoundManager sound{settings};
    Controller entries[Count];
    std::unique_ptr<Manager> manager;
    Native() {
        sound.log=Log;
        sound.system=&mixer;
        Run("withCue={musicCue='dramatic second movement'} integer={musicCue=27}");
        CUISceneManager::CheckSize(0x0fffffff);
        CUISceneManager::CheckControllerCount(0x3fffffff);
        for (auto check:{CUISceneManager::CheckSize,CUISceneManager::CheckControllerCount}) {
            try { check(0x40000000); std::abort(); }
            catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
        }
    }
    void Begin() {
        settings.verbose=trial&1;
        manager=std::make_unique<Manager>(&sound);
        Check(!manager->Dispatch(123) && !manager->Current() && !manager->Parent());
        std::vector<CUISceneManager::Scene> scenes(Count);
        for (int i=0;i<Count;++i) {
            auto& s=scenes[i];
            auto& e=entries[i];
            e.Prepare(i);
            s.parent=controllers::Parent(i);
            s.initial=Initial(i);
            s.controller=Exists(i) ? &e : nullptr;
            s.parameters=Global(Params(i));
            s.persistent=Persistent(i);
            Dependencies(i,[&](int id) { s.dependencies.push_back(id); });
            Transitions(i,[&](int k,int t,bool h) { s.transitions.push_back({k,t,h}); });
            s.onInitial=[i] { Trace('I',i); };
        }
        manager->Configure(std::move(scenes),Active());
    }
    void Enter(int id) { manager->Enter(id); }
    void Leave(int id) { manager->Leave(id); }
    int Index(UISceneController* p) { return p ? static_cast<Controller*>(p)->id : -1; }
    void Dispatch(int event) {
        manager->ClearQueues();
        manager->bubble=(event==6 && trial%5==2);
        bool result=manager->Dispatch(event);
        Check(manager->Event()==event);
        Trace('R',result);
        Trace('S',manager->Active());
        Trace('P',manager->Processing());
        Trace('C',Index(manager->Current()));
        Trace('Q',Index(manager->Parent()));
        for (int i=0;i<Count;++i) {
            if (manager->IsIn(i)) Trace('A',i);
            auto child=manager->LastChild(i);
            if (child!=-1) Trace('H',i*100+child);
        }
        for (int i:manager->Leaving()) Trace('X',i);
        for (int i:manager->Entering()) Trace('E',i);
    }
    void End() {
        manager.reset();
        for (auto& e:entries) e.OnEvent(0);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace controllers
int main(int argc,char** argv) {
    return controllers::Run<controllers::Native>(argc,argv);
}
