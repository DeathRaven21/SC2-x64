#include "steam_callback.h"

namespace steamcallback32 {
struct Original {
    alignas(8) U raw[0x660/4]{};
    Original() {
        Word(0x18f207c)=platform=P(raw);
        U queue=platform+0x22c;
        Word(queue)=P(std::calloc(1,4));
        Word(Word(queue))=queue;
        Word(Callback(Players))=0x13a4e6c;
        Word(Callback(Players)+8)=1107;
        Call(0xb0c6c0,{platform,Callback(Connected)});
        Call(0xb0c760,{platform,Callback(Disconnected)});
        Call(0xb0c800,{Callback(Slot::Created)});
        Call(0xb0c910,{Callback(Slot::Entered)});
        Call(0xb0ca20,{Callback(Data)});
        Call(0xb0cb30,{platform,Callback(Invite)});
    }
    ~Original() {
        const U dtor[7]={0xb0c620,0xb0c700,0xb0c7a0,0xb0c870,0xb0c980,0xb0ca90,0xb0cb70};
        for (int j=6;j>=0;--j) Call(dtor[j],{Callback(Slot(j))});
        Call(0xaff760,{platform+0x22c});
        if (U event=Word(platform+0x14)) asyncnetwork32::CloseEvent(event);
        Check(!asyncnetwork32::liveEvents);
        Word(0x18f207c)=0;
    }
    void Register(Slot s) {
        U fn=s==Connected?0xb0d360:s==Disconnected?0xb0d3b0:0xb0d400;
        Call(fn,{0,0,0,0,Callback(s),platform});
    }
    void Set(Slot s,Id id) {
        U fn=s==Players?0xb0c5d0:s==Slot::Created?0xb0c820:s==Slot::Entered?0xb0c930:0xb0ca40;
        Call(fn,{0,0,0,0,Callback(s)},{U(id),U(id>>32),platform});
    }
    Id Request(Slot s) { return gamefinder32::WideAt(Callback(s)+16); }
    void Run(Slot s,U* data,bool extended,bool error,Id handle) {
        auto cb=Callback(s),table=Word(cb);
        if (extended) Call(Word(table),{0,cb},{P(data),U(error),U(handle),U(handle>>32)});
        else Call(Word(table+4),{0,cb},{P(data)});
        std::printf(" (%u.%d.%u)",U(B(platform+0x359)),int(Word(platform+0x528)),Word(platform+0x248));
    }
    void Flush() { Call(0xafe380,{0,0,0,0,platform+0x22c}); }
};
} // namespace steamcallback32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    steamcallback32::Prepare();
    return steamcallback::Run<steamcallback32::Original>(argc,argv);
}
