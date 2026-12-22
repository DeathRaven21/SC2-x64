#include "steam_profile.h"
#include "../steamstats_fixture.h"

namespace steamstats {
using profile32::B;
using profile32::Word;
using profile32::Func;
struct Host {
    static bool HasStats() { return trial.Stats(); }
    static bool HasUser() { return trial.User(); }
    static bool LoggedOn() { return trial.LoggedOn(); }
    static U App() { return trial.App(); }
    static Id UserId() { return trial.UserId(); }
    static Id Request(Id id) { return steamstats::Request(id); }
    static void Watch(U event,U size,Id pending,bool active) {
        steamstats::Watch(event,size,pending,active);
    }
    static bool __thiscall GetInt(U,const char* key,int* value) { return ReadInt(key,*value); }
    static bool __thiscall GetFloat(U,const char* key,float* value) { return ReadFloat(key,*value); }
    static bool __thiscall PutInt(U,const char* key,int value) { return WriteInt(key,value); }
    static bool __thiscall PutFloat(U,const char* key,float value) { return WriteFloat(key,value); }
    static bool __thiscall Rate(U,const char* key,float n,double seconds) { return Update(key,n,seconds); }
    static bool __thiscall Save(U) { return StoreData(); }
    static void Prepare() {
        using Service=profile32::Services<Host>;
        Service::Prepare();
        Service::callbacks[1]=Func(GetFloat);
        Service::callbacks[2]=Func(GetInt);
        Service::callbacks[3]=Func(PutFloat);
        Service::callbacks[4]=Func(PutInt);
        Service::callbacks[5]=Func(Rate);
        Service::callbacks[10]=Func(Save);
    }
};
static float Number(U bits) { float f;std::memcpy(&f,&bits,4);return f; }
struct Original {
    U owner[0x58/4]{},self=P(owner),received=self+0x20,stored=self+0x40;
    Original() {
        // Restore startup values between trials in this in-memory image.
        for (U i=0;i<181;++i) std::memset(reinterpret_cast<void*>(0x15206d8+i*28+12),0,16);
        B(0x18f2340)=trial.Enabled();
        Check(Call(0xb058a0,{},{self})==self);
        Check(Word(self+0x14)==181 && Word(self+0x10)==0x15206d8);
        Check(profile32::Wide(self+8)==trial.App());
        U demo[5]{},result[8]{0x13a4dec,0,1101};
        Check(Call(0xb0bea0,{self,P(demo)})==P(demo));
        Call(0xb0cf70,{0,0,0,0,P(demo),self});
        auto set=[&](Id token) {
            Call(0xb0bdb0,{0,0,0,0,P(result)},{U(token),U(token>>32),self});
        };
        set(trial.RequestId(33));
        set(trial.RequestId(34));
        if (trial.i&1) set(0);
        Call(0xb0be00,{P(result)});
        Call(0xb0bee0,{P(demo)});
    }
    ~Original() {
        if (trial.i&1) Check(Call(0xb05960,{0,self},{0})==self);
        else Call(0xb05980,{0,self});
    }
    U Row(U i) { return Word(self+0x10)+i*28; }
    void DescribeRow(U n) {
        auto p=Row(n);
        Check(Word(p)==n);
        Describe(n,Word(p+4),reinterpret_cast<const char*>(Word(p+8)));
    }
    bool Ready() const { return B(self+0x18); }
    bool RequestAgain() { return Call(0xb059e0,{},{self})&255; }
    bool Store() { return Call(0xb05ab0,{},{self})&255; }
    Id Pending() { return profile32::Wide(received+0x10); }
    void Receive(Packet& p) { profile32::Deliver(received,P(&p)); }
    void Receive(Packet& p,bool failed,Id id) { profile32::Deliver(received,P(&p),failed,id); }
    void Stored(Packet& p,bool extended) {
        if (extended) profile32::Deliver(stored,P(&p),true,0x1177551111222299ULL);
        else profile32::Deliver(stored,P(&p));
    }
    void Change() {
        Call(0xb05c80,{180,self},{0x7ffffff0});
        Call(0xb05bc0,{180,self},{99});
        Call(0xb05bc0,{0,self},{U(-27)});
        Call(0xb05c50,{178,self,0,0,0,0,Bits(-23.75f)});
        Call(0xb05b80,{178,self},{Bits(1.125f)});
        Call(0xb05ca0,{0,22,self,0,0,0,Bits(19.25f)});
        Call(0xb05bf0,{22,0,self},{Bits(-2.5f),Bits(2.125f)});
        Call(0xb05bf0,{61,0,self},{Bits(77.5f),Bits(1.25f)});
        Call(0xb05c50,{181,self,0,0,0,0,Bits(1)});
        Call(0xb05b80,{256,self},{Bits(1)});
        Check(!Call(0xb05d10,{181,self}) && !CallSSE(0xb05ce0,{0xffff,self}));
    }
    void Show() {
        U entry=Row(22);
        U f=CallSSE(0xb05ce0,{178,self});
        Check(f==CallSSE(0xb05d40,{178,self}));
        Snapshot(Ready(),Pending(),int(Call(0xb05d10,{180,self})),Number(f),
                 Number(Word(entry+20)),Number(Word(entry+24)));
    }
};
} // namespace steamstats
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    steamstats::Host::Prepare();
    return steamstats::Run<steamstats::Original>(argc,argv);
}
