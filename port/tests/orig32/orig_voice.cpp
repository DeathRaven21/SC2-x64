#include "gsm_message.h"
#include "console.h"
#include "classic_locale.h"
#include "../voice_fixture.h"
#include <windows.h>
#include <cstdarg>

namespace voicetest {
using bvser32::Word;
using gsmplayer::Record;
using gsmplayer::Message;
using gsmplayer::MessageStream;
template<class T> static U Address(T fn) { return P(reinterpret_cast<void*>(fn)); }
static constexpr U self=0x18f0b38;
static U local;
static U __cdecl LocalPlayer() { return local; }
static void __cdecl WriteLog(const char* format,...) {
    char text[512]{};
    va_list args;
    va_start(args,format);
    std::vsnprintf(text,sizeof text,format,args);
    va_end(args);
    Log(text);
}

struct Connection {
    U* vt;
    U head[258]{},slots[9]{},index=0;
    Connection():vt(slots) {
        Call(0x4a4220,{0,0,P(head)});
        slots[8]=Address(SteamId);
    }
    ~Connection() { Call(0x4a94b0,{P(this)}); }
    static long long* __thiscall SteamId(Connection* c,long long* out) {
        *out=Id(c->index);
        return out;
    }
    void Dispatch(Message& m) { Check(Call(0x4a44a0,{P(&m),0,P(head)})&255); }
};

struct Net {
    U* vt;
    U slots[13]{},control[3]{0,1,1};
    Net():vt(slots) { slots[12]=Address(Send); }
    static void __thiscall Send(Net*,U* msg,Connection* c) {
        Packet(c->index,reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
};
struct Codec {
    U* vt;
    U slots[12]{};
    Codec():vt(slots) {
        slots[7]=Address(Start);
        slots[8]=Address(Stop);
        slots[9]=Address(AvailableBytes);
        slots[10]=Address(CaptureData);
        slots[11]=Address(DecodeData);
    }
    static void __thiscall Start(Codec*) { std::putchar('+'); }
    static void __thiscall Stop(Codec*) { std::putchar('-'); }
    static int __thiscall AvailableBytes(Codec*,U* count,U* raw) { return Available(*count,*raw); }
    static int __thiscall CaptureData(Codec*,U compressed,void* dst,U capacity,U* size,
                                     U plain,void* output,U raw,U* rawSize) {
        Check(compressed==1 && !plain && !output);
        return Capture(dst,capacity,*size,raw,*rawSize);
    }
    static int __thiscall DecodeData(Codec*,const void* src,U size,void* dst,U capacity,U* written) {
        return Decode(src,size,dst,capacity,*written);
    }
};
static Codec* __cdecl CodecHost() {
    static Codec codec;
    return &codec;
}

static void Prepare() {
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    SetImport(0x10c5494,reinterpret_cast<void*>(InitializeCriticalSection));
    SetImport(0x10c5490,reinterpret_cast<void*>(DeleteCriticalSection));
    SetImport(0x10c5488,reinterpret_cast<void*>(EnterCriticalSection));
    SetImport(0x10c5484,reinterpret_cast<void*>(LeaveCriticalSection));
    SetImport(0x10c5b30,reinterpret_cast<void*>(CodecHost));
    HookJump(0xad81d0,reinterpret_cast<void*>(LocalPlayer));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(WriteLog));
    static const char* args[]{"voice"};
    Word(0x16875a0)=1;
    Word(0x16875a4)=P(args);
    Call(0x50fd20);
    Word(0x1936e20)=0;
    Check(Call(0xa99820,{},{0x18f2130})==0x18f2130);
}

struct Original {
    Connection connections[4];
    Record players[4];
    Net net;
    Original() {
        for (U i=0;i<4;++i) {
            connections[i].index=i;
            auto p=P(&players[i]);
            auto id=Id(i);
            std::memcpy(players[i].fields,&id,sizeof id);
            Word(p+0x10)=Uid(i);
            Fill(i,[p](U offset,const std::string& text) {
                Call(0x405770,{0,p+offset},{P(text.data()),U(text.size())});
            });
            auto& map=*reinterpret_cast<sti32::strings::RawMap*>(p+0x94);
            sti32::strings::Insert(map,{"local","transient"},true);
        }
        local=P(&players[0]);
        Word(0x18f2088)=trial%8?local:0;
        Word(0x18f208c)=P(&net);
        Word(0x18f2090)=P(net.control);
        Call(0x108da40);
        Check(!Word(self+0x18) && !Word(self+0x28) && !Word(self+0xdc));
        U other[3]{0,1,2};
        U dest[]{0,P(other)};
        for (int k=0;k<2;++k)
            Check(Call(0xa9b3d0,{0x18f208c,0,0,0,P(dest)})==P(dest));
        Check(other[2]==1 && dest[0]==P(&net) && net.control[2]==2);
        U empty[2]{};
        Call(0xa9b3d0,{P(empty),0,0,0,P(dest)});
        Check(!dest[0] && !dest[1] && net.control[2]==1);
        U proxy[4]{};
        Check(Call(0xa9b860,{P(proxy)},{self})==P(proxy));
        Check(proxy[0]==0x139ebc8 && proxy[3]==self);
        Call(0x4a44c0,{},{P(proxy)});
        Record copy;
        Check(Call(0xa9b410,{local},{P(&copy)})==P(&copy));
        Check(Call(0xa9b410,{P(&copy)},{P(&copy)})==P(&copy));
        Check(Word(P(&copy)+0x9c)==1 && Word(P(&copy)+0x98)!=Word(local+0x98));
    }
    ~Original() {
        Call(0x10be4d0);
        Check(net.control[2]==1);
        Word(0x18f2088)=Word(0x18f208c)=Word(0x18f2090)=0;
    }
    void Initialize(U i) {
        U raw[41]{};
        Check(Call(0xa7c5b0,{0,P(&players[i])},{P(raw)})==P(raw));
        Regs regs{0,0,0,0,self};
        call_orig(0xa9b270,&regs,raw,41);
        Check(Word(self+0xdc) && net.control[2]==2);
    }
    void Shutdown() {
        Call(0xa9b510,{0,self});
        Check(!Word(self+0x18) && !Word(self+0x28));
    }
    void Expire() { Check(net.control[1]==1); net.control[1]=0; }
    void Start() { Call(0xa9b7d0,{self}); }
    void Stop() { Call(0xa9b800,{self}); }
    void Toggle() { Call(0xa9b820,{self}); }
    void Key() {
        auto* command=console32::FindCommand("UIToggleVoice");
        Check(command && command->value==0xb064f0);
        Check(!std::strcmp(command->help,
            "UIToggleVoice - Called on key bound request to activate voice recording."));
        Call(command->value);
    }
    void Update() { Call(0xa9b670,{},{self}); }
    void CallbackAdd(Callback fn) { Call(0xa9ace0,{0,0,0,0,self},{Address(fn)}); }
    void CallbackRemove(Callback fn) { Call(0xa9ad20,{0,0,0,0,self},{Address(fn)}); }
    void Register(U slot,U connection) {
        Call(0xa9adb0,{0,0,0,0,0,self},{P(&players[slot]),connection?P(&connections[connection]):0});
    }
    void Unregister(U uid) { Call(0xa9af20,{0,self},{uid}); }
    void Slots(U slot,bool occupied) {
        for (U i=0x45;i<=0x50;++i)
            Check(bool(connections[slot].head[2+i])==(occupied && i>=0x46 && i<0x50));
    }
    bool HasVoice(U uid) { return Call(0xa9aad0,{0,self},{uid})&255; }
    bool Muted(U uid) { return Call(0xa9ab80,{0,self},{uid})&255; }
    bool RemoteMuted(U uid) { return Call(0xa9ac30,{0,self},{uid})&255; }
    void SetStatus(U uid,bool flag) { Call(0xa9ad60,{0,0,0,0,self},{U(flag),uid}); }
    void SetRemote(U slot,bool flag) { Call(0xa9afc0,{0,P(&players[slot]),self},{U(flag)}); }
    void SetMute(U uid,bool flag) { Call(0xa9b0b0,{0,self},{uid,U(flag)}); }
    void Status(bool theirs,bool ours) {
        Message msg(0x47,2);
        msg.start[3]=char(theirs);
        msg.start[4]=char(ours);
        connections[1].Dispatch(msg);
    }
    void Signal(U slot,U type) {
        Message msg(type);
        U receiver=Word(self+0xdc);
        Call(0xa9b880,{0,receiver},{P(&msg),P(connections[slot].head)});
    }
    void Sound() {
        Message msg(0x46,7);
        std::memcpy(msg.start+3,"\3\0\0\0mic",7);
        connections[1].Dispatch(msg);
    }
    bool Send() {
        static const char* data="xyz";
        return Call(0xa9a320,{},{self,3,0,0,P(data),P(data)+3})&255;
    }
    void IncomingMute(U slot,bool value) {
        Message msg(0x48);
        MessageStream out(msg,false);
        out.Write(P(&players[slot]));
        Call(0xb83460,{0,P(&out)},{U(value)});
        connections[slot].Dispatch(msg);
    }
    void Drain() {
        U buffer=Call(0xa9a8c0,{0,self},{Uid(1)});
        Check(buffer && Call(0xa9a8c0,{0,self},{Uid(1)})==buffer);
        char out[16];
        Call(0xb35710,{sizeof out,0,0,0,buffer},{P(out)});
        Dump(out,sizeof out);
    }
};
} // namespace voicetest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    Call(0x108ed40);
    voicetest::Prepare();
    int result=voicetest::Run<voicetest::Original>(argc,argv);
    Call(0xa7c6f0,{},{0x18f2130});
    Call(0x109c120);
    Call(0x10bedf0);
    console32::FinishCommands();
    return result;
}
