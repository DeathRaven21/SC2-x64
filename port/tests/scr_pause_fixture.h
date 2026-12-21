#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace scrpause {
using U=std::uint32_t;
static constexpr U mainThread=123,types=41;
static void Check(bool value) { if (!value) std::abort(); }
struct Frame {
    U sequence,thread,owner,detail;
    std::string source;
    int line;
    unsigned polls=0;
    bool signaled=false;
    U Event() const { return 91+sequence; }
};
static Frame* current;
static unsigned depth;
static void Start();
static void Finish();
static void Pause(Frame&);
static void Resume(bool step);
static void Inspect(const Frame&);
static unsigned Size();
static unsigned Steps();
static bool Stepping(U owner);

static void RunOne(U i) {
    Frame frame{i,(i&1u)?i+4000:mainThread,(i*17u)%types,i*511u+0xf123u,
                std::string(i%75,char('a'+i%26)),int(i*101u)-100};
    auto* outer=current;
    current=&frame;
    ++depth;
    Pause(frame);
    Check(frame.signaled && Size()==depth-1);
    std::printf(" %d %u\n",int(Stepping(frame.owner)),Steps());
    current=outer;
    --depth;
}
static U Created() {
    std::printf(" +%u",current->Event());
    return current->Event();
}
static void Posted(int type,const std::string& path,int line) {
    Check(current->line==line && current->source==path);
    std::printf("p%d:%d:%s",type,line,path.c_str());
}
static void Closed(U handle) {
    Check(handle==current->Event() && current->signaled);
    std::printf(" -%u",handle);
}
static void Signaled(U handle) {
    Check(handle==current->Event() && !current->signaled);
    current->signaled=true;
    std::putchar('s');
}
static bool Waited(U handle,U timeout) {
    Frame& f=*current;
    Check(handle==f.Event() && timeout==(f.thread==mainThread?0:UINT32_MAX));
    if (++f.polls>12) std::abort();
    std::putchar(timeout?'w':'p');
    if (f.signaled) return true;
    Inspect(f);
    Check(Size()==depth);
    if (depth==1 && f.polls==1 && f.sequence%5==0) {
        RunOne(f.sequence+100003u);
        Inspect(f);
        Check(Size()==depth);
    }
    if (timeout || f.polls>f.sequence%9) Resume(bool(f.sequence&2u));
    return f.signaled;
}
static bool Pending() {
    std::putchar('?');
    return current->polls%5==4;
}
static void Dispatch() { std::putchar('d'); }
static bool Idle() { std::putchar('i');return current->polls%3==1; }
static int Run(unsigned count) {
    Start();
    Resume(true);
    Resume(false);
    Check(!Size() && !Steps());
    for (unsigned i=0;i<count;++i) RunOne(i);
    Finish();
    return 0;
}
} // namespace scrpause
