#include "materialize.h"
#include "sim_spawn.h"
#include "ref_view.h"
#include "../unitgifts_fixture.h"

namespace materialize {
static U reply,bpAddress,recipient,armyAddress;
static U __thiscall FindUnit(void*,const reftest::Text* name) {
    std::printf("[%s]",reftest::Data(*name));return bpAddress;
}
static U __stdcall Create(U memory,spawn32::Creation* request) {
    Check(memory && request->bp==bpAddress && request->builder==recipient && request->army==armyAddress);
    Check(!request->data[0]);
    Call(0xefe003,{},{memory});
    TraceCreation(request->pose,request->mode,request->flag24,request->flag25,request->flag30);
    return reply;
}
struct Entry { U active; reftest::Text name; };
struct OriginalGifts : Original {
    using Original::Original;
    unit32::Unit upgrade;
    U targetArmy[0x310/4]{0x137c9bc};
    Entry offers[5]{},targets[5]{};
    void Give(U i,U layer,const float* pose) {
        Check(!vm.Run(giftScript));
        if (i%7==5) Check(!vm.Run("builder.OnGiveUnitUpgrade=false"));
        if (i%11==5) Check(!vm.Run("upgrade.OnStopBeingBuilt=nil"));
        reply=upgrade.Obj();bpAddress=P(bp);recipient=builder.Obj();armyAddress=P(targetArmy);
        Call(0x4fb060,{},{upgrade.Entity()});unit32::SetupEntity(upgrade.Entity(),true);
        scripttask32::Attach(vm,upgrade.Entity(),"upgrade");
        rules.methods[15]=P(reinterpret_cast<void*>(FindUnit));
        Call(0x80b790,{0,armyAddress},{1});
        Word(recipient+0x1ac)=s;Word(recipient+0x1b0)=armyAddress;
        Word(recipient+0x154)=layer;
        std::memcpy(reinterpret_cast<void*>(recipient+0xa0),pose,28);
        for (U k=0;k<5;++k) {
            offers[k].active=(i>>k)&1;
            offers[k].name.assign(offered[k],std::strlen(offered[k]));
            targets[k].name.assign(received[k],std::strlen(received[k]));
        }
        Word(u+0x600)=P(offers);Word(u+0x604)=P(offers+5);
        Word(recipient+0x600)=P(targets);Word(recipient+0x604)=P(targets+5);
        Call(0x799a10,{},{u,recipient});
        for (const auto& item:targets) Show(item.active);
        Call(0x4fb400,{},{upgrade.Entity()});
    }
};
} // namespace materialize
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x1450b08,0x7a5e04,0x7a5dcd,-24);
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0x7958b0,reinterpret_cast<void*>(materialize::Create));
    int result=materialize::GiftCases<materialize::OriginalGifts>(argc,argv);
    scripttask32::Finish();
    return result;
}
