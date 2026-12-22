#pragma once
#include "custom_ai_controls.h"
#include "../customaiwidgets_fixture.h"

namespace customaiwidgets {
using namespace customaicontrols;
static void __cdecl NoTexture() {}
__attribute__((naked)) static void SelectedTexture() { __asm__("movl %edi,%eax\n\tret $4"); }
static U measured;
extern "C" __attribute__((used)) inline U __cdecl RangeWidth(const char* text) {
    if (std::strcmp(text,"WWWW")==0) return measured;
    return floats::Bits(listbox::Width(text));
}
static __attribute__((naked)) void MeasureLabel() {
    asm volatile("pushl 4(%esp); call _RangeWidth;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
static const char *imagePath,*barPath;
static void __stdcall ImageTexture(const char* name) { imagePath=name; }
static void __thiscall BarTexture(const char* name) { barPath=name; }
struct OriginalScene : Scene {
    std::vector<U> extraDefinitions;
    static U __thiscall Reset(U* node,U* event) {
        Check(node[0x54/4]==8 && event[0]==0x17 && !Byte(P(node)+0x84));
        return 1;
    }
    OriginalScene() {
        HookJump(0x42a660,reinterpret_cast<void*>(MeasureLabel));
        HookJump(0xb17f00,reinterpret_cast<void*>(ImageTexture));
        HookJump(0xb254f0,reinterpret_cast<void*>(BarTexture));
        HookJump(0xb11c10,reinterpret_cast<void*>(Reset));
        HookJump(0xb10d70,reinterpret_cast<void*>(SelectedTexture));
        HookJump(0xb28260,reinterpret_cast<void*>(NoTexture));
        HookJump(0xb10000,reinterpret_cast<void*>(NoTexture));
    }
    U Build(Case t,U operation) {
        Field(self+0x44)=t.Width();
        Field(self+0x48)=t.Height();
        measured=floats::Bits(t.Measure());
        imagePath=barPath=nullptr;
        U row=Create(operation,t.Title(),t.Left(),t.Top());
        if (operation!=0xc386d0) Check(int(Field(row))==t.Left() && int(Field(row+4))==t.Top());
        return row;
    }
    int Find(U node) {
        if (!node) return -1;
        for (U p=scene[2];p!=scene[3];p+=4)
            if (Field(p)==node) return (p-scene[2])/4;
        return -2;
    }
    void Events(U p,U sentinel) {
        if (p==sentinel) return;
        Events(Field(p),sentinel);
        Word(Field(p+12));
        for (U pair=Field(p+0x14);pair!=Field(p+0x18);pair+=56) {
            Text(Read(pair));
            Text(Read(pair+28));
        }
        Events(Field(p+8),sentinel);
    }
    void Trace(U node) {
        const U type=Field(node+0x54);
        Layer(type,Read(node+0x58),Find(Field(node+0x40)),(Field(node+0x2c)-Field(node+0x28))/4,
              Field(node+0x4c),Byte(node+0x78),Byte(node+0x79),
              Field(node+8),Field(node+16),Field(node+12),Field(node+20));
        if (type==2) Text(imagePath);
        if (type==17) {
            Text(barPath);
            Word(Field(node+0xa4));Word(Field(node+0xa8));
            Word(Field(node+0x84));Word(Byte(node+0x88));Word(Byte(node+0xb0));
        }
        if (type==6) {
            Label(Read(node+0xa8),Read(node+0x7c),Field(node+0xe8));
            Word(Field(Field(node+0x48)+0x80));
            Word(Field(Field(node+0x48)+0x84));
        }
        if (type==7) for (U i=0;i<4;++i) Text(Read(node+0xa0+i*28));
        if (type==8) {
            Word(Byte(node+0x84));
            for (U checked:{0u,1u}) for (U state:{0u,1u,2u}) {
                Byte(node+0x84)=static_cast<unsigned char>(checked);
                Field(node+0x9c)=state;
                U name=Call(0xb10f60,{0,0,0,0,node});
                Text(reinterpret_cast<const char*>(name));
            }
            Text(Read(node+0x178));Text(Read(node+0x108));
            Field(node+0x9c)=0;
            Byte(node+0x84)=0;
        }
        Word(Field(node+0x3c));
        U sentinel=Field(node+0x38);
        Events(Field(sentinel+4),sentinel);
        if (!Byte(node+0x7b)) extraDefinitions.push_back(Field(node+0x48));
    }
    void Release(U row,U operation) {
        Call(operation,{},{self,row});
        Check(scene[2]==scene[3] && !vm.Top());
        // Dynamically allocated definitions without the owns flag are
        // independent of the deleting destructor in the original.
        for (U p:extraDefinitions) Call(0xbbc8a0,{},{p});
        extraDefinitions.clear();
    }
};
} // namespace customaiwidgets