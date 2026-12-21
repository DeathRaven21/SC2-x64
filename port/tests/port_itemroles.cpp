#include "strategyitem_native.h"
#include "../src/moho/AiItemLinks.h"
#include "../src/moho/Sim.h"

namespace strategyitem {
struct Native : Data {
    template<class T> static void CheckRole(Item* item,bool blank) {
        auto ref=REF_MakeDynamic(item);
        Require(ref.mObj==item && ref.mType==RTYPE_Of<T>());
        Require(REF_UpcastStatic(ref,RTYPE_Of<Item>()).mObj==item);
        Require(bool(dynamic_cast<AiSkirmishEngineerItem*>(item))==std::is_same_v<T,AiSkirmishEngineerItem>);
        Require(bool(dynamic_cast<AiSkirmishFactoryItem*>(item))==std::is_same_v<T,AiSkirmishFactoryItem>);
        Require(bool(dynamic_cast<AiSkirmishFormItem*>(item))==std::is_same_v<T,AiSkirmishFormItem>);
        if (blank) Require(item->mValid && item->mConditions.empty());
    }
    template<class T> static void CheckType() {
        auto* type=bptest::Describe<T>();
        alignas(T) unsigned char storage[sizeof(T)];
        RRef ref{};
        auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3]);
        place(&ref,storage);
        Require(ref.mObj==storage && ref.mType==type);
        CheckRole<T>(static_cast<T*>(ref.mObj),true);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(storage);
    }
    static void Register() {
        STRATEGY_RegisterItemLinks();
        STRATEGY_RegisterItemLinks();
        SER_RunHelpers();
        Sim sim;
        Native sample;
        sample.brain.mSim=&sim;
        AiSkirmishEngineerItem engineer(sample.brain,"staging",sample.spec.bp);
        AiSkirmishFactoryItem factory(sample.brain,"staging",sample.spec.bp);
        CheckRole<AiSkirmishEngineerItem>(&engineer,true);
        CheckRole<AiSkirmishFactoryItem>(&factory,true);
        for (Item* item:{static_cast<Item*>(&engineer),static_cast<Item*>(&factory)})
            Require(item->mName=="test" && item->mBaseName=="staging" &&
                    item->mBlueprint==&sample.spec.bp && item->mBrain==&sample.brain);
        Item base;
        Require(REF_MakeDynamic(&base).mType==RTYPE_Of<Item>());
        CheckType<AiSkirmishEngineerItem>();
        CheckType<AiSkirmishFactoryItem>();
        CheckType<AiSkirmishFormItem>();
    }
    static void Finish() { Require(!CAiBrain::InstanceCount()); }
    template<class A> void Transfer(A& a,U i) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        spec.Bind(a);
        if constexpr (read) a.PreRegister(REF_MakeDynamic(&brain));
        else a.PreRegisterOwned(REF_MakeDynamic(&brain));
        std::unique_ptr<Item> items[3];
        U mode=Plan{i}.Mode();
        bool owned=mode<=1;
        auto prepare=[&](auto* tag,U j) {
            using T=std::remove_pointer_t<decltype(tag)>;
            if (read && owned) return;
            auto ref=RTYPE_Of<T>()->NewRef();
            items[j].reset(static_cast<T*>(ref.mObj));
            CheckRole<T>(items[j].get(),true);
            Fill(*items[j],{i+j*71+(read?33u:0u)});
        };
        prepare(static_cast<AiSkirmishEngineerItem*>(nullptr),0);
        prepare(static_cast<AiSkirmishFactoryItem*>(nullptr),1);
        prepare(static_cast<AiSkirmishFormItem*>(nullptr),2);
        std::vector<Item*> aliases;
        if (!read && owned) aliases={items[1].get(),items[2].get(),items[0].get(),items[1].get(),nullptr};
        if (!mode) Field(a,aliases);
        for (U j=0;j<3;++j) {
            auto& p=items[j];
            if (owned) TransferOwned(a,p);
            else {
                auto* type=REF_MakeDynamic(p.get()).mType;
                if (mode==2) {
                    RRef owner{};
                    if constexpr (read) a.Read(type,p.get(),&owner);
                    else a.Write(type,p.get(),&owner);
                } else if constexpr (read) type->mSerLoad(&a,p.get(),1,nullptr);
                else type->mSerSave(&a,p.get(),1,nullptr);
            }
            Require(bool(p));
            Check(*p,{i+j*71});
        }
        if (mode==1) Field(a,aliases);
        if (owned) {
            Require(aliases.size()==5 && !aliases.back());
            for (U j=0;j<4;++j) Require(aliases[j]==items[(j+1)%3].get());
        }
        CheckRole<AiSkirmishEngineerItem>(items[0].get(),false);
        CheckRole<AiSkirmishFactoryItem>(items[1].get(),false);
        CheckRole<AiSkirmishFormItem>(items[2].get(),false);
    }
    void Write(FILE* f,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,i);
    }
    void Read(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,i);
    }
};
} // namespace strategyitem

int main(int argc,char** argv) {
    try { return simarmy::Cases<strategyitem::Native>(argc>1?std::atoi(argv[1]):512,"itemroles64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"itemroles %s\n",e.what()); return 2; }
}