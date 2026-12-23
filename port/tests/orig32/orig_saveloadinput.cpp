#include "save_load_files.h"
#include "frontend_scene.h"
#include "blueprint.h"
#include "../saveloadinput_fixture.h"

namespace saveloadinput {
using frontend32::Byte;
using frontend32::Scene;
using frontend32::Control;
constexpr U handlers[]{0xc90850,0xc90920,0xc909f0,0xc90a70,0xc90b50,0xc90c90};
static Control* buttons;
static int RowOf(U p) {
    for (int j=0;j<9;++j) if (buttons[j].Address()==p) return j;
    Check(false);
    return -1;
}
static void Change(U p) { Refreshed(RowOf(p),int(Word(p+0x98))); }
static void __thiscall Visible(U self,U show) { Check(self==menu && !show);Close(); }
static void __stdcall RefreshList(U self) { Check(self==menu);Populate(); }
static void __thiscall Save(const Text* name) { Action("save",name->c_str()); }
static void __stdcall Load(const Text* name) { Action("load",name->c_str()); }
static void __stdcall Erase(const Text* name) { Action("erase",name->c_str()); }
static void __stdcall Fit(U) {}
static Text& At(U p) { return *reinterpret_cast<Text*>(p); }

struct Original : OriginalServices {
    script32::State vm;
    Scene scene;
    Control group,button[9],label[9],edit,list;
    Text items[3]{};
    U children[9]{},packed[9][32]{},world[0x480/4]{};
    Original() {
        Begin();
        frontend32::Prepare();
        frontend32::refresh=Change;
        HookJump(0xc8c6b0,reinterpret_cast<void*>(Visible));
        HookJump(0xc8e200,reinterpret_cast<void*>(RefreshList));
        HookJump(0xc8cb90,reinterpret_cast<void*>(Save));
        HookJump(0xc8d9d0,reinterpret_cast<void*>(Load));
        HookJump(0xc8de90,reinterpret_cast<void*>(Erase));
        HookJump(0xb16e90,reinterpret_cast<void*>(Fit));
        Word(0x18ca654)=P(vm.wrapper);
        Word(0x18ca63c)=HasWorld()?P(world):0;
        blueprint32::Run(vm,Script());
        blueprint32::Get(P(vm.wrapper),world+0x460/4,"scenario");
        Word(menu)=scene.Address();
        Word(menu+4)=i&1;
        Word(menu+0x30)=U(Total());
        stats32::Init(At(menu+0x34),"");
        scene.Reset(true,true);
        buttons=button;
        group.data[10]=group.data[11]=P(children);
        group.data[12]=P(children+9);
        for (int j=0;j<9;++j) {
            auto& node=button[j];
            node.Init(NameAt(j).c_str());
            label[j].Init(KeyAt(j).c_str());
            stats32::Init(At(label[j].Address()+0x7c),LabelAt(j).c_str());
            packed[j][0x5c/4]=U(j);
            node.data[0x48/4]=P(packed[j]);
            node.data[0x50/4]=Enabled()?U(j):~0u;
            node.data[21]=7;
            node.data[2]=0;node.data[3]=100;node.data[4]=U(j*25);node.data[5]=U(j*25+20);
            node.Flag(0x78)=1;
            Call(0xb121f0,{0,0,0,0,0,node.Address()},{group.Address()});
            scene.Add(node);
            scene.Add(label[j]);
        }
        list.Init("lb_manager");
        edit.Init("edit_name");
        stats32::Init(At(edit.Address()+0x80),"original filename");
        scene.Add(edit);
        scene.Add(list);
        for (int j=0;j<3;++j) stats32::Init(items[j],choices[j]);
        list.data[0xc4/4]=P(items);
        list.data[0xc8/4]=P(items+3);
        list.data[0xd0/4]=i%6-2;
    }
    ~Original() {
        for (auto& item:items) stats32::Take(item);
        for (auto& node:label) stats32::Take(At(node.Address()+0x7c));
        stats32::Take(At(edit.Address()+0x80));
        stats32::Take(At(menu+0x34));
        blueprint32::Release(world+0x460/4);
        Word(0x18ca654)=Word(0x18ca63c)=Word(menu)=Word(menu+0x28)=0;
    }
    void Pick(int row,int first) {
        Word(menu+0x28)=button[row].Address();
        Word(menu+0x2c)=U(first);
    }
    std::string Suggest() {
        Text result{};
        Check(Call(0xc8f800,{},{menu,P(&result)})==P(&result));
        return stats32::Take(result);
    }
    std::string Key(bool existing) {
        Text result{};
        Check(Call(existing?0xc90080:0xc8ffa0,{},{P(&result)})==P(&result));
        return stats32::Take(result);
    }
    void Send(U action,U key,U type=0,U b=0,U axis=0,int vertical=0,int y=0) {
        U event[20]{};
        event[0]=type;event[6]=key;event[10]=axis;event[14]=b;
        event[11]=U(vertical)<<16;event[12]=U(y)<<16;
        Check(frontend32::Dispatch(handlers[action],list,event,"long event text for cleanup"));
    }
    void Dump() {
        State(RowOf(Word(menu+0x28)),int(Word(menu+0x2c)),At(edit.Address()+0x80).c_str(),At(menu+0x34).c_str());
    }
    void Finish() {
        Check(!vm.Top());
        std::printf(" %s\n",blueprint32::Result(vm).c_str());
    }
};
} // namespace saveloadinput
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return saveloadinput::Run<saveloadinput::Original>(argc,argv);
}
