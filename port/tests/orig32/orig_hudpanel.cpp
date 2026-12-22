#include "user_list.h"
#include "frontend_scene.h"
#include "../hudpanel_fixture.h"

namespace userlist {
static U input[0x60/4]{},list,panel;
static U __cdecl Input() { Trace('i');return P(input); }
static void __cdecl Focus(U e) { Check(e==0x18f3aa8 || e==list);Trace(e==list?'l':'w'); }
static void __cdecl ShowWorld() { Trace('W'); }
static void __cdecl HideWorld() { Trace('H'); }
static void __cdecl Show(U p) { Check(p==panel);Trace('+'); }
static void __cdecl Hide(U p) { Check(p==panel);Trace('-'); }
static void __stdcall Controller(U p,U tick) { Slots('C',Word(p+8),tick); }
static void __stdcall Common(U p,U tick) { Slots('P',Word(p+8),tick); }
static void __stdcall Ability(U p,U tick) { Slots('A',Word(p+8),tick); }
static void __stdcall Setup(U p) { Slots('S',Word(p+8),false); }

struct PanelProbe : Original {
    frontend32::Scene scene;
    frontend32::Control abilities,label,group;
    U vtable[15]{},controller[1]{P(vtable)},records[7]{};
    PanelProbe() {
        abilities.Init("l_abils");
        label.Init("label_abil_name");
        group.Init("g_firemode");
        list=abilities.Address();
        panel=scene.Address();
        vtable[14]=P(reinterpret_cast<void*>(Input));
        Word(0x18ca5d0)=P(controller);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        Word(0x18f351c)=P(records);
    }
    ~PanelProbe() {
        for (U p:{0x18ca5d0,0x18ca66c,0x18ca770,0x18f351c,0x18f3520,0x18f33d0}) Word(p)=0;
    }
    void Test(U i) {
        PanelTrial t{i};
        orders32::Selection members;
        for (U j=0;j<t.Count();++j) members.Append(units[j].Address());
        std::memcpy(view.data+0x4cc/4,members.data,sizeof members.data);
        scene.Reset(t.Bit(0),t.Bit(1));
        scene.Add(abilities);
        scene.Add(label);
        scene.Add(group);
        label.Flag(0x78)=group.Flag(0x78)=1;
        Word(0x18f33d0)=t.Missing()?0:panel;
        Byte(0x18f33d8)=t.Bit(2);
        Byte(0x18ca540)=t.Bit(3);
        Byte(view.Address()+0x560)=t.Bit(4);
        Byte(0x18f2556)=t.Bit(5);
        Byte(0x18cae00)=t.Bit(6);
        Word(0x18f3520)=P(records)+(t.Bit(7)?28:0);
        Byte(P(input)+0x5c)=t.Bit(8);
        switch (t.Mode()) {
        case 0: case 1: Call(0xbc3c30,{0,t.Mode()});break;
        case 2: Call(0xbc3de0);break;
        case 3: Call(0xbc41a0,{members.Address()});break;
        }
        Result(Byte(0x18f33d8),scene.Visible(),Byte(P(input)+0x5c),label.Flag(0x78),group.Flag(0x78));
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    userlist::Prepare({});
    frontend32::focus=userlist::Focus;
    HookJump(0xb28320,reinterpret_cast<void*>(frontend32::Focus));
    HookJump(0xc28290,reinterpret_cast<void*>(userlist::HideWorld));
    HookJump(0xc283f0,reinterpret_cast<void*>(userlist::ShowWorld));
    HookJump(0xbc8ba0,reinterpret_cast<void*>(userlist::Controller));
    HookJump(0xbc47a0,reinterpret_cast<void*>(userlist::Common));
    HookJump(0xbc6d80,reinterpret_cast<void*>(userlist::Ability));
    HookJump(0xbc84f0,reinterpret_cast<void*>(userlist::Setup));
    return userlist::Run<userlist::PanelProbe>(argc,argv);
}
