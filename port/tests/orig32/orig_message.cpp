#include "orig32.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace messages {
using U=uint32_t;
static U& Word(U addr) { return *reinterpret_cast<U*>(addr); }
struct Input {
    U* vtable;
    char *begin,*pos,*end;
    U tail[3]{};
    U blocking=0,nonBlocking=0;
    explicit Input(std::string& data) {
        static U slots[10]{};
        slots[3]=P(reinterpret_cast<void*>(Read));
        slots[4]=P(reinterpret_cast<void*>(ReadNonBlocking));
        vtable=slots;
        begin=pos=end=data.data();
    }
    void Offer(unsigned n) { end=pos+n; }
    unsigned Offset() const { return unsigned(pos-begin); }
    unsigned Blocking() const { return blocking; }
    unsigned NonBlocking() const { return nonBlocking; }
    unsigned Copy(char* out,unsigned n) {
        auto count=std::min(n,unsigned(end-pos));
        std::memcpy(out,pos,count);
        pos+=count;
        return count;
    }
    static U __thiscall Read(Input* self,char* out,U n) { ++self->blocking; return self->Copy(out,n); }
    static U __thiscall ReadNonBlocking(Input* self,char* out,U n) {
        ++self->nonBlocking;
        return self->Copy(out,n);
    }
};

struct Message {
    char *start,*end,*capacity,*original;
    char buffer[64];
    U received;
    Message() { Call(0x4a9420,{P(this)}); }
    Message(uint8_t type,U size) : received(0) { Call(0x4a93a0,{},{P(this),type,size}); }
    ~Message() { Call(0x4a9440,{0,0,0,0,P(this)}); }
    Message(const Message&)=delete;
    uint8_t Type() const { return uint8_t(*start); }
    const char* Data() const { return start; }
    char* Payload() { return start+3; }
    unsigned PayloadSize() const { return Call(0x4a3e90,{P(this)}); }
    unsigned Size() const { return unsigned(end-start); }
    unsigned Capacity() const { return unsigned(capacity-start); }
    void SetType(uint8_t type) { Call(0x4a3d80,{P(this),0,type}); }
    void Resize(U size) { Call(0x4a3d90,{P(this)},{size}); }
    void Reset(uint8_t type,U size) { Call(0x4a3d40,{P(this)},{type,size}); }
    void Append(const char* data,U n) { Call(0x4a3e60,{P(data),n,0,0,P(this)}); }
    bool Read(Input& source) { return bool(Call(0x4a3dc0,{P(this)},{P(&source)})&255); }
};
static_assert(offsetof(Message,received)==0x50);
struct Reader : Message {
    bool ReadNonBlocking(Input& source) {
        return bool(Call(0x4a3ee0,{P(this),0,0,0,0,P(&source)})&255);
    }
    void Clear() { Call(0x4a9440,{0,0,0,0,P(this)}); }
    unsigned Received() const { return received; }
};
struct View {
    U* slots;
    char *readStart,*readPos,*readEnd,*writeStart,*writePos,*writeEnd;
    Message* message;
    View(Message& data,bool readOnly) {
        Call(readOnly ? 0x4a4070 : 0x4a3fe0,{P(this),P(&data)});
        if (P(slots)!=0x13424b0 || message!=&data) std::abort();
    }
    ~View() {
        if (writeStart) Call(slots[0],{0,P(this)},{0});
        else Call(0x4a4060,{P(this)});
        if (P(slots)!=0x13a6bc8) std::abort();
    }
    unsigned Read(char* out,unsigned n) { return Call(slots[3],{0,P(this)},{P(out),n}); }
    bool Write(const char* data,unsigned n) { return bool(Call(slots[7],{0,P(this)},{P(data),n})&255); }
    bool End() { return bool(Call(slots[6],{0,P(this)})&255); }
    unsigned ReadAt() { return unsigned(readPos-readStart); }
    unsigned Written() { return unsigned(writePos-writeStart); }
    void Rewind() { Call(0x4a40c0,{0,0,P(this)}); }
    void WriteMessage(const Message& data) { Call(0x4a3eb0,{0,P(&data),0,0,0,P(this)}); }
};
struct Receiver {
    U* slots;
    U prev,next,id;
    explicit Receiver(U n) : id(n) {
        static U vt[]{P(reinterpret_cast<void*>(Receive))};
        slots=vt;
        prev=next=P(&prev);
    }
    ~Receiver() {
        Call(0x4a44c0,{},{P(this)});
        if (prev!=P(&prev) || next!=prev || P(slots)!=0x13424a8) std::abort();
    }
    static void __thiscall Receive(Receiver* self,Message* msg,U dispatcher) {
        if (Word(dispatcher+8+4*msg->Type())!=P(self)) std::abort();
        msg->Payload()[0]=char(self->id);
    }
};
struct Dispatcher {
    U vt=0;
    U head[258];
    Dispatcher() { Call(0x4a4220,{0,0,P(head)}); }
    ~Dispatcher() {
        if (vt) Call(0x4a94b0,{P(this)});
        else Call(0x4a4260,{0,0,0,0,P(head)});
        if (head[0]!=P(head) || head[1]!=P(head)) std::abort();
    }
    void Add(U first,U end,Receiver& receiver) {
        Call(0x4a4330,{P(head)},{first,end,P(&receiver)});
    }
    void Remove(U first,U end,Receiver& receiver) {
        for (U p=head[1];p!=P(head);p=Word(p+4)) {
            if (Word(p+20)==first && Word(p+24)==end && Word(p+28)==P(&receiver)) {
                Call(0x4a4420,{0,0,p,0,0,P(head)});
                return;
            }
        }
        std::abort();
    }
    bool Dispatch(Message& msg) { return bool(Call(0x4a44a0,{P(&msg),0,P(head)})&255); }
};
struct Connection : Dispatcher { Connection() { vt=0x13440fc; } };
} // namespace messages
#include "../message_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return messages::Run(argc>1 ? std::atoi(argv[1]) : 2048);
}
