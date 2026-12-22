#pragma once
#include "custom_ai_widgets.h"
#include "../customaidefs_fixture.h"
namespace customaidefs {
using customaiwidgets::OriginalScene;
using customaicontrols::self;
using customaicontrols::Byte;
static void __fastcall Unbind(U,const char*) {}
struct OriginalDefs : OriginalScene {
    U popup[40]{},list[40]{};
    std::vector<U> detached,objects;
    OriginalDefs() {
        Field(self+0x5c)=P(popup);Field(self+0x60)=P(list);
        HookJump(0xb27250,reinterpret_cast<void*>(Unbind));
        Field(self+0x54)=P(parent);
        Byte(self+0x20)=1;
        Check(!vm.Run(setup));
    }
    void Setup(Case t) {
        Field(self+0x44)=t.Width();Field(self+0x48)=t.Height();
        Field(self+0x4c)=t.Left();Field(self+0x50)=t.Top();
        customaiwidgets::measured=floats::Bits(t.Measure());
        Check(!vm.Run(t.Init().c_str()));
    }
    static U Next(U p,U nil) {
        if (Field(p+8)!=nil) {
            p=Field(p+8);
            while (Field(p)!=nil) p=Field(p);
            return p;
        }
        U parent=Field(p+4);
        while (parent!=nil && Field(parent+8)==p) { p=parent;parent=Field(p+4); }
        return parent;
    }
    void OptionData(U p) {
        objects.push_back(p);
        U type=Field(p+8),name=p+Option::name[type],entry=Field(name+60);
        State(type,Byte(p+4),0,entry!=0);
        Text(Read(name));Text(Read(name+28));Text(Read(p+12));Text(Read(p+40));
        if (type==0) {
            U group=Field(Field(entry+16)+0x40);
            detached.push_back(group);
            if (!Byte(group+0x7b)) extraDefinitions.push_back(Field(group+0x48));
            for (U i:{0x44,0x48,0x4c}) Word(Field(p+i));
            Word(Field(Field(entry+0x1c)+0xa4));
        } else if (type==1) {
            Text(Read(p+0x64));
            for (U where:{p+0x44,p+0x54}) {
                for (U s=Field(where+4);s!=Field(where+8);s+=28) Text(Read(s));
            }
        } else if (type==2) Word(Field(p+0x44));
        else Text(Read(p+0x44));
        U map=type==0?p+0x50:type==1?p+0x80:name+64;
        for (U node=Field(Field(map+4));node!=Field(map+4);) {
            Word(Field(node+12));
            if (type==3) Text(Read(node+16));else Word(Field(node+16));
            node=Next(node,Field(map+4));
        }
    }
    void Dump() {
        Counts(Field(self+0x24),Field(self+0x4c),Field(self+0x50),(Field(self+8)-Field(self+4))/48,
               (Field(self+0x30)-Field(self+0x2c))/4,(scene[3]-scene[2])/4,Field(self+0x40),Field(self+0x84));
        for (U p=Field(self+4);p!=Field(self+8);p+=48) {
            Text(Read(p));
            for (U q=Field(p+32);q!=Field(p+36);q+=4) OptionData(Field(q));
        }
        for (U p=Field(self+0x2c);p!=Field(self+0x30);p+=4) OptionData(Field(p));
        for (U nil=Field(self+0x80),node=Field(nil);node!=nil;node=Next(node,nil)) {
            Text(Read(node+12));
            Word(U(std::find(objects.begin(),objects.end(),Field(node+40))-objects.begin()));
        }
        for (U p=scene[2];p!=scene[3];p+=4) {
            U item=Field(p);
            Text(Read(item+0x58));
            for (U n:{8,12,16,20}) Word(Field(item+n));
            U associated=0;
            for (U nil=Field(self+0x3c),node=Field(nil);node!=nil;node=Next(node,nil))
                if (Field(node+12)==item) associated=Field(node+16);
            Word(associated?1+U(std::find(objects.begin(),objects.end(),associated)-objects.begin()):0);
            if (Field(item+0x54)==6) Text(Read(item+0x7c));
            if (!Byte(item+0x7b)) extraDefinitions.push_back(Field(item+0x48));
        }
    }
    void Clear() {
        Call(0xc33010,{0,self},{0,~0u});
        Check(scene[2]==scene[3] && !vm.Top());
        for (U item:detached) Call(0xb211f0,{0,0,0,0,P(scene),item});
        for (U p:objects) {
            customaiowners::Release(Field(p+8),p);
            Call(0xbbc8a0,{},{p});
        }
        for (U p:extraDefinitions) Call(0xbbc8a0,{},{p});
        extraDefinitions.clear();
        objects.clear();
        detached.clear();
    }
};
struct Runtime : script32::Runtime {
    Runtime() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        Call(0xb5d550);
        Call(0x1092df0);Call(0x1092e10);
        for (U descriptor:{0x1577880u,0x15778a4u}) {
            U t=bvser32::Lookup(descriptor);
            Check(t && Call(Slot(t,8),{0,t})==t);
        }
    }
    ~Runtime() { Call(0x10c0730);Call(0x10c06f0); }
};
} // namespace customaidefs