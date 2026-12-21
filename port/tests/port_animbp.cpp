#include "anim_native.h"
#include "../src/moho/RandomStream.h"
#include <fcntl.h>
#include <io.h>

namespace animtest {
struct Rules : Spec {
    std::unique_ptr<RRawAnimBlueprint> catalog[8];
    std::string found;
    RRawAnimBlueprint* FindRawAnim(const RResId& id) override {
        const auto& key=id.mName;
        found+=key+";";
        if (key.empty() || key.back()=='3') return nullptr;
        Check(key.back()>='0' && key.back()<='7');
        return catalog[key.back()-'0'].get();
    }
    Rules() {
        for (auto& raw:catalog) raw=std::make_unique<RRawAnimBlueprint>("sample",this);
    }
    int Index(RRawAnimBlueprint* p) {
        if (!p) return -1;
        for (int k=0;k<8;++k) if (catalog[k].get()==p) return k;
        std::abort();
    }
};

struct Driver : Fixture {
    Rules rules;
    std::unique_ptr<RRawAnimBlueprint> raw;
    std::unique_ptr<RAnimPackBlueprint> pack;
    void Metadata() {
        Enum<EAnimEventTriggerType>();
        Enum<EAnimEventDirection>();
        Enum<EAnimEventCommandType>();
        Fixture::Metadata<RAnimEventArgsBlueprint>();
        Fixture::Metadata<RAnimEventBlueprint>();
        Fixture::Metadata<RAnimEventsBlueprint>();
        Fixture::Metadata<RRawAnimBlueprint>();
        Fixture::Metadata<RAnimPackEntry>();
        Fixture::Metadata<RAnimPackBlueprint>();
        RAnimEventBlueprint event;
        Check(event.mTime==-1 && event.mTrigger==-1 && event.mType==-1 && !event.mDirection && !event.mOwner);
        auto& args=event.mArgs;
        Check(args.mIntArg1==-1 && args.mIntArg2==-1 && !args.mVectorArg1.x && !args.mVectorArg1.y && !args.mVectorArg1.z);
        event.SetLoopTime();
        Check(event.mTime==-2);
        event.mDirection=AED_Reverse;
        event.SetLoopTime();
        Check(!event.mTime);
        RAnimPackEntry entry;
        Check(entry.mLikelihood==1 && !entry.mRawAnim);
    }
    void MakeRaw(const std::string& name) { raw=std::make_unique<RRawAnimBlueprint>(name,&rules); }
    void LoadRaw() { Load(*raw); }
    void TraceRaw() {
        auto& list=raw->mEvents;
        Check(list.mOwner==raw.get());
        for (auto& event:list.mEvents) Check(event.mOwner==&list);
        for (auto* group:{&list.mOnStart,&list.mTimed,&list.mOnEnd}) {
            std::putchar('[');
            for (auto* event:*group) {
                Check(event>=list.mEvents.data() && event<list.mEvents.data()+list.mEvents.size());
                std::printf("%u,",unsigned(event-list.mEvents.data()));
            }
            std::putchar(']');
        }
        Print();
    }
    void DropRaw(bool) { raw.reset(); }
    void MakePack(const std::string& name) { pack=std::make_unique<RAnimPackBlueprint>(name,&rules); }
    void LoadPack() { rules.found.clear(); Load(*pack); }
    void TracePack(U seed) {
        std::printf("%s %d",rules.found.c_str(),pack->mTotalLikelihood);
        CMersenneTwister generator(seed);
        for (int i=0;i<35;++i)
            std::printf(" %d",rules.Index(pack->Select(i<2 ? nullptr : &generator)));
        std::printf(" %d",generator.mIndex);
        for (U bound:{0u,1u,3u,0x80000000u,0xffffffffu})
            std::printf(" %08x",AnimRandomBelow(generator,bound));
        Print();
    }
    void DropPack(bool) { pack.reset(); }
};
} // namespace animtest

int main(int argc,char** argv) {
    if (argc>1 && std::string(argv[1])=="--input") _setmode(_fileno(stdin),_O_BINARY);
    Moho::ANIM_RegisterReflection();
    gpg::SER_RunHelpers();
    int rc=animtest::Exercise<animtest::Driver>(argc,argv);
    animtest::Check(!Moho::RBlueprint::InstanceCount());
    return rc;
}
