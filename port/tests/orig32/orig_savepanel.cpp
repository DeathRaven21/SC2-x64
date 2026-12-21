#include "spatial_entities.h"
#include "../savepanel_fixture.h"

namespace savepanel {
static U& Word(U at) { return *reinterpret_cast<U*>(at); }
using Scene=U[82];
constexpr U menu=0x18f73b0;
static Scene scene,edit,list,labels[4];
static U methods[11]{};
struct Short {
    U empty=0;
    char value[16]{};
    U size=0,capacity=15;
    void Set(const char* name) {
        size=std::strlen(name);
        if (size>=16) std::abort();
        capacity=15;
        std::memcpy(value,name,size+1);
    }
};
static U functions[4],choice;
static Short result;
static U __stdcall Find(U,const char* name) {
    if (!std::strcmp(name,"edit_name")) return P(edit);
    if (!std::strcmp(name,"lb_manager")) return P(list);
    if (!std::strcmp(name,"label_title")) return P(labels);
    if (!std::strncmp(name,"label_b0",8)) return P(labels[name[8]-'0']);
    std::abort();
}
static void __thiscall Enable(void*,U) {}
static void __thiscall Disable(void*) {}
static void __stdcall SetText(void* label,Short* value,U,U) {
    std::memcpy(label,value->value,16);
}
extern "C" Short* SaveLabel(Short* output,const char* key) {
    output->Set(key);
    return output;
}
static void __attribute__((naked)) Label() {
    asm("pushl %edi; pushl 8(%esp); call _SaveLabel; addl $8,%esp; ret $4");
}
extern "C" void SaveBinding(const char* key,U function) {
    if (!std::strcmp(key,"ManagerListSelect")) functions[3]=function;
    else if (!std::strncmp(key,"ManagerButton",13)) functions[key[13]-'1']=function;
    else std::abort();
}
static void __attribute__((naked)) Bind() {
    asm("pushl 4(%esp); pushl %edi; call _SaveBinding; addl $8,%esp; ret $4");
}
static void __attribute__((naked)) Skip() { asm("ret"); }
static void __attribute__((naked)) SkipArg() { asm("ret $4"); }
// Stop before the filename validation and save/load services. Neither this
// process nor the original callbacks read, modify or delete any save files.
static void __thiscall Save(Short* name) { choice=1; result=*name; }
static void __stdcall Load(Short* name) { choice=2; result=*name; }
static void Observe() {
    spatial32::Prepare();
    HookJump(0xb20fc0,reinterpret_cast<void*>(&Find));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(&SetText));
    HookJump(0xb27a70,reinterpret_cast<void*>(&Label));
    HookJump(0xb27110,reinterpret_cast<void*>(&Bind));
    HookJump(0xb27250,reinterpret_cast<void*>(&Skip));
    HookJump(0xb26e50,reinterpret_cast<void*>(&Skip));
    HookJump(0xc8e200,reinterpret_cast<void*>(&SkipArg));
    HookJump(0xb16e90,reinterpret_cast<void*>(&SkipArg));
    HookJump(0xc8cb90,reinterpret_cast<void*>(&Save));
    HookJump(0xc8d9d0,reinterpret_cast<void*>(&Load));
    methods[9]=P(reinterpret_cast<void*>(&Enable));
    methods[10]=P(reinterpret_cast<void*>(&Disable));
    Word(0x18ca540)=0;
    Word(0x18ca63c)=0;
}
static void Send(U address,U button) {
    U event[12]{};
    event[6]=button;
    if (!(Call(address,{},{0,P(event),0,0,0,0,0,0,15})&255)) std::abort();
}
struct Original {
    const Case& test;
    Short entries[32];
    float font[16]{};
    explicit Original(const Case& test):test(test) {
        std::memset(reinterpret_cast<void*>(menu),0,0x54);
        std::memset(edit,0,sizeof edit);
        std::memset(list,0,sizeof list);
        edit[0]=P(methods);
        edit[0x98/4]=15;
        Word(menu)=P(scene);
        Word(menu+4)=unsigned(test.load);
        Word(menu+0x20)=15;
        Word(menu+0x50)=0x100;
        scene[9]=0;
        list[4]=test.top;
        list[5]=test.top+test.height;
        for (int i=0;i<test.count;++i) entries[i].Set(test.names[i].c_str());
        list[0xc4/4]=P(entries);
        list[0xc8/4]=P(entries+test.count);
        list[0xd0/4]=~0u;
        list[0xd8/4]=test.first;
        font[5]=test.advance;
        font[9]=test.leading;
        list[0xbc/4]=P(font);
    }
    void Open() {
        Call(0xc8c6b0,{0,menu},{1});
        if (!scene[9] || !(Word(menu+0x50)&1)) std::abort();
        std::printf("%u ",edit[30]&255);
        for (auto& label:labels) std::printf("%s ",reinterpret_cast<char*>(label));
    }
    int Row(float y) const {
        U bits;
        std::memcpy(&bits,&y,4);
        return int(Call(0xb1d8b0,{0,P(list),0,0,0,0,bits}));
    }
    void Select(int index) {
        list[0xd0/4]=index;
        Send(functions[3],0);
        std::printf("'%s' %u %u ",reinterpret_cast<char*>(edit+0x84/4),edit[0xf8/4],edit[0xfc/4]);
    }
    void Confirm(U button) {
        choice=0;
        Send(functions[0],button);
        std::printf("%u ",choice);
        if (choice) std::printf("%s.sav",result.value);
        std::printf(" ");
    }
    void Cancel(U button) {
        Send(functions[2],button);
        std::printf("%d",scene[9]?0:3);
    }
};
} // namespace savepanel

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    savepanel::Observe();
    return savepanel::Run<savepanel::Original>(argc>1?std::atoi(argv[1]):512);
}
