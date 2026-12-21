#include "freshgame_native.h"

namespace freshgame {
struct Partial : IEffectManager {
    IEffect* CreateAttached(Entity&,int,const char*,int,bool) override { std::abort(); }
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override { std::abort(); }
    void Destroy(IEffect&) override { std::abort(); }
};
struct Hooks final : Partial {
    std::string events;
    void Update() override { events+='u'; }
    void Collect() override { events+='c'; }
};

void Test(const Request& d) {
    ScriptState source;
    LaunchInfoNew launch;
    Prepare(launch,source,d);
    RRuleGameRulesImpl rules(source.Get());
    mapbdf::Reader input;
    CDiskWatchHost watch;
    {
        Partial partial;
        Hooks hooks;
        SimSessionOptions options;
        options.noProps=true;
        options.watch=&watch;
        if (d.id%6==4) options.effects=&hooks;
        if (d.id%6==5) options.effects=&partial;
        SimBoot boot;
        auto* map=launch.mMap.get();
        SimInit init{mapcosts::source,nullptr,&input,nullptr,false,Load,
                     [](STIMap&,lua_State*){ return true; }};
        boot.Launch(launch,rules,init,options);
        auto& s=boot.State();
        auto* L=s.mLua;
        Require(!launch.mMap && s.mMap==map && SIM_FromLua(L)==&s &&
                s.mCommandActions && s.mCommandTasks && s.mBeatServices && s.mPathGrids);
        Run(L,Check());
        Show(s.mArmies.size());Show(s.mFocusArmy);Show(s.mRandom->mTwister.mState[0]);
        for (auto* army:s.mArmies) {
            auto& c=army->mConstant;
            Name(c.mArmyName.c_str());Name(c.mPlayerName.c_str());
            auto& v=army->mVariable;
            for (auto& value:v.mEconomy.mValues) for (int j=0;j<3;++j) Show(Bits(value[j]));
        }

        Trace(L);
        if (options.effects==&partial) {
            for (unsigned i=0;i<2;++i) {
                bool caught=false;
                try {
                    if (i) s.mBeatServices->AfterEntities();
                    else s.mBeatServices->AfterRecon();
                } catch (const std::logic_error&) { caught=true; }
                Require(caught);
            }
            s.mEffects=&hooks;
        }
        if (!options.effects) Require(dynamic_cast<CEffectManagerImpl*>(s.mEffects));
        else Require(s.mEffects==&hooks);
        auto first=s.mTick;
        for (unsigned i=0;i<d.count+1;++i) {
            s.mBeatComplete=false;
            SIM_Advance(s,1);
            Require(s.mBeatComplete && s.mTick==first+int(i)+1);
            if (options.effects) {
                Require(hooks.events=="uc");
                hooks.events.clear();
            }
            Show(s.mTick);Show(s.mTickComplete);Show(s.mRandom->mTwister.mState[0]);
            for (auto* army:s.mArmies)
                for (auto& v:army->mVariable.mEconomy.mValues)
                    for (int j=0;j<3;++j) Show(Bits(v[j]));
            gpg::MD5Digest digest;
            s.mSync.Final(digest.data());
            for (auto word:digest) Show(word);
            ++s.mBeat;
        }
        Run(L,"assert(finalized==1) kept=nil");
        lua_gc(L,LUA_GCCOLLECT,0);
        Run(L,"assert(finalized==11)");
        boot.DestroySession();
        boot.DestroySession();
        Trace(L);
    }
    Require(watch.Empty() && !ScrDiskWatcherTask::InstanceCount() && !CAiBrain::InstanceCount());
    std::putchar('\n');
}
} // namespace freshgame
int main(int argc,char** argv) {
    using namespace freshgame;
    Register();
    RULES_RegisterReflection();
    gpg::SER_RunHelpers();
    DISK_SetFileSystem(std::make_unique<Files>());
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):128;
    for (unsigned i=0;i<n;++i) Test(Request(i));
    DISK_SetFileSystem({});
}
