#include "launchinfo_fixture.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/GameTime.h"
#include "gpg/Platform.h"

void PLAT_QueryPerformanceCounter(std::int64_t* p) { *p=launch::SampleTime(); }
void PLAT_QueryPerformanceFrequency(std::int64_t* p) { *p=10000000; }

namespace launch {
using namespace Moho;
using namespace gpg;
using ArmiesVector=std::vector<ArmyLaunchInfo>;
static RType* session;
struct Driver {
    alignas(LaunchInfoNew) unsigned char storage[sizeof(LaunchInfoNew)];
    RRef ref;
    using Construct=RRef*(*)(RRef*,void*);
    static void Init() {
        // An earlier menu clock reading must contribute to the restart seed.
        Check(GameTicks()==31);
        LAUNCH_RegisterReflection();
        SER_RunHelpers();
        session=RTYPE_Of<LaunchInfoNew>();
        auto describe=[](RType* t,std::size_t size) {
            Check(t->mSize==int(size) && t->mSerLoad && t->mSerSave);
            unsigned mask=0;
            for (int i=0;i<6;++i) if (t->mFuncs[i]) mask|=1u<<i;
            std::printf("%s %d %u\n",t->GetName(),t->mVersion,mask);
        };
        describe(RTYPE_Of<ArmyLaunchInfo>(),sizeof(ArmyLaunchInfo));
        describe(RTYPE_Of<LaunchInfoBase>(),sizeof(LaunchInfoBase));
        describe(session,sizeof(LaunchInfoNew));
        describe(RTYPE_Of<ArmiesVector>(),sizeof(ArmiesVector));
        Check(session->mBases.size()==1 && session->mBases[0].mType==RTYPE_Of<LaunchInfoBase>());
        RRef absent{};
        reinterpret_cast<Construct>(session->mFuncs[3])(&absent,nullptr);
        Check(!absent.mObj && absent.mType==session);
    }
    Driver() {
        if (trial%2) ref=session->NewRef();
        else reinterpret_cast<Construct>(session->mFuncs[3])(&ref,storage);
        Check(ref.mType==session);
    }
    ~Driver() {
        if (trial%2) ref.Delete();
        else reinterpret_cast<void(*)(void*)>(session->mFuncs[5])(storage);
    }
    LaunchInfoNew& Value() { return *static_cast<LaunchInfoNew*>(ref.mObj); }
    void Fill() {
        auto& v=Value();
        Check(v.AsNew()==&v && !v.AsLoad());
        v.mScenarioMods=Text(1);
        v.mScenarioInfo=Text(2);
        v.mUnknown6c=Text(3);
        v.mUnknown64=int(trial*0x9e3779b9u);
        v.mUnknown68=int(~trial);
        v.mUnknown88=trial&1;
        v.mUnknown8c=trial;
        v.mUnknown90=trial+2;
        v.mUnknown94=trial+7;
        v.mUnknown98=true;
        v.mUnknown9c=31;
        v.mRandomSeed=0x80000000u+trial;
        v.mMap=std::make_unique<STIMap>(4,4);
        auto index=RTYPE_Of<ArmiesVector>()->IsIndexed();
        index->SetCount(&v.mArmies,Armies()+4);
        index->SetCount(&v.mArmies,Armies());
        for (U i=0;i<Armies();++i) {
            auto entry=index->SubscriptIndex(&v.mArmies,int(i));
            Check(entry.mType==RTYPE_Of<ArmyLaunchInfo>() && entry.mObj==&v.mArmies[i]);
            for (U j=0;j<(i+trial)%9;++j) v.mArmies[i].mCommandSources.Add(Source(i,j));
        }
        auto t=RTYPE_Of<ArmiesVector>();
        Lexical(t->GetLexical({&v.mArmies,t}),&v.mArmies);
        for (U i=0;i<Players();++i) v.mCommandSources.push_back({i,Text(i+30),i+900});
        for (U i=0;i<Teams();++i) v.mTeamInfo.push_back(Text(i+4));
    }
    static void Describe(const LaunchInfoNew& v) {
        Print(U(v.mMap!=nullptr));
        String(v.mScenarioMods); String(v.mScenarioInfo);
        Print(U(v.mArmies.size()));
        for (auto& army:v.mArmies) {
            auto& set=army.mCommandSources;
            Print(set.mFirstWord); Print(U(set.mWords.size()));
            for (auto p=set.mWords.mStart;p!=set.mWords.mEnd;++p) Print(*p);
        }
        Print(U(v.mCommandSources.size()));
        for (auto& entry:v.mCommandSources) {
            Print(entry.mIndex); String(entry.mName); Print(entry.mId);
        }
        Print(v.mUnknown64); Print(v.mUnknown68); String(v.mUnknown6c);
        Print(U(v.mUnknown88)); Print(v.mUnknown8c); Print(v.mUnknown90);
        Print(v.mUnknown94); Print(U(v.mUnknown98)); Print(v.mUnknown9c);
        Print(U(v.mTeamInfo.size()));
        for (auto& t:v.mTeamInfo) String(t);
        Print(v.mRandomSeed);
    }
    void Describe() { Describe(Value()); }
    void Restart() {
        LaunchInfoLoad saved;
        Check(!saved.AsNew() && saved.AsLoad()==&saved && !saved.Restart());
        saved.mOriginal=Value().Restart();
        auto restart=saved.Restart();
        Check(restart==saved.mOriginal && restart.use_count()==2);
        if (!Value().mArmies.empty()) Value().mArmies[0].mCommandSources.Add(1024);
        Describe(*restart);
    }
    void PrepareLoad(Driver& input) {
        auto& v=Value();
        auto& source=input.Value().mArmies;
        if (trial%2) v.mArmies.resize(Armies()+7);
        else if (Armies()) v.mArmies.resize(1);
        if (!v.mArmies.empty()) v.mArmies[0].mCommandSources.mUnused04=0x55555555;
        v.mArmies=source;
        if (Armies()) Check(v.mArmies[0].mCommandSources.mUnused04==0x55555555);
        Describe();
        v.mScenarioMods="old"; v.mScenarioInfo="stale data"; v.mUnknown6c.clear();
        v.mUnknown64=0; v.mUnknown68=0; v.mUnknown88=!v.mUnknown88;
        v.mRandomSeed=0; v.mTeamInfo.resize(1); v.mTeamInfo.front()="old team";
        v.mArmies.resize(3);
    }
    void Save(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.Write(session,ref.mObj,nullptr);
    }
    void Load(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.Read(session,ref.mObj,nullptr);
    }
};
} // namespace launch

int main(int argc,char** argv) { return launch::Run<launch::Driver>(argc,argv,"launch_port.tmp"); }
