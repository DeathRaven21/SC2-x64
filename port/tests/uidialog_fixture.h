#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace uidialog {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U v;std::memcpy(&v,&f,4);return v; }
inline int Alias(const char* name,const char* file) {
    std::printf(" load(%s,%s)",name,file);
    return !std::strcmp(name,"dialog")?0:!std::strcmp(name,"tutorial_dialog")?1:2;
}
inline void Bind(const char* name,U id) { std::printf(" +%s.%u",name,id); }
inline void Drop(const char* name) { std::printf(" -%s",name); }
inline void Play(const char* name) { std::printf(" sound(%s)",name); }
inline void State(bool open,bool ready,U step,float remaining,int focus) {
    std::printf(" [%u%u.%u.%08x.%d]",unsigned(open),unsigned(ready),step,Bits(remaining),focus);
}
inline char Texture(const std::string& path) {
    if (path.empty()) return '-';
    if (path=="/textures/ui/common/360/hd/loadscreen/progress_o.dds") return '*';
    Check(path=="/textures/ui/common/360/hd/loadscreen/progress_u.dds");
    return '.';
}
inline void Node(bool visible,const std::string& text) {
    std::printf("%c",visible?'+':'-');
    if (!text.empty()) std::printf("(%s)",text.c_str());
}
inline std::string Name(unsigned n) {
    const char* fixed[]={"g_main","t_dialog","g_buttons","a","b","label_a_context","label_b_context"};
    if (n<7) return fixed[n];
    if (n>=35) return "waiting_"+std::to_string(n-34);
    const char* button[]={"g_button_","b_1_","t_1_","b_2_","t_2_","b_3_","t_3_"};
    return button[n%7]+std::to_string(n/7-1);
}
inline int Parent(unsigned n) {
    if (n<7 || n>=35) return -1;
    if (!(n%7)) return 2;
    return n%7%2?int(n-n%7):int(n-1);
}
struct Case {
    U i;
    bool Controller() const { return i&1; }
    bool Tutorial() const { return i&2; }
    bool Pause() const { return i&4; }
    bool Wait() const { return i&8; }
    bool World() const { return i&16; }
    bool HasSession() const { return (i%11)!=3; }
    bool Restore() const { return (i%9)!=6; }
    bool Blocked() const { return (i%31)==12; }
    bool ControllerBlocked() const { return (i%23)==7; }
    bool Present(U n) const {
        if (n>=2 && n<=6) return true;
        return ((i+n*19)%13)!=3;
    }
    bool Visible(U n) const { return ((i+n*3)&4)!=0; }
    bool Active(U n) const { return ((i+n*5)&8)!=0; }
    const char* Label(U n) const {
        const char* values[]={nullptr,"","OK","A longer button caption for the fixture"};
        return values[(i/(n==0?5:n==1?17:53))%4];
    }
    bool Callback(U n) const { return (i+n)%5!=1; }
    U Action() const { return Controller()?3:(i/2)%3; }
    U Type() const { return Controller()?(i%9==1?13:16):(i%7==2?5:7); }
    U Key() const { return (i/4)%3; }
    U Button() const { return i%5==0?4:(i/2)%2+2; }
};
constexpr const char* message="This is an offline dialog fixture";
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Case t{i};
        Probe p(t);
        p.Visible(true);
        p.Initialize();
        if (i%6==1) p.ShowText();
        p.Show();
        p.Dump();
        if (i%5==4) p.Visible(true);
        if (i%7==1) p.Wait(true);
        for (float delta:{0.f,0.25f,0.25f,-1.f,0.5f,2.f}) p.Update(delta);
        if (i%17==0) for (int j=0;j<10;++j) p.Update(0.5f);
        p.Dump();
        p.Action();
        if (i%3==2) p.Press((i/3)%3);
        p.Dump();
        p.Visible(false);
        p.Visible(false);
        p.Shutdown();
        p.Visible(true);
        std::puts("");
    }
    return 0;
}
} // namespace uidialog