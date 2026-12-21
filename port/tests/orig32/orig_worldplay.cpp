#include "user_play.h"
#include "selection_sets.h"
#include "sim_unit_map.h"
#include "camera.h"
#include "spatialtree.h"
#include "../worldplay_fixture.h"

namespace freshproduction {
struct Input : Click {
    using Click::Click;
    static U __thiscall GetCamera(U* self) { return self[1]; }
    static U __thiscall CameraMode(U*) { return 0; }
    void PickProduct(U* widget,orders32::SelectionView& view,orders32::Unit& unit,const Plan& plan) const {
        U v=view.Address(),u=unit.Address(),db=v+0x68;
        gpg::Vector3 p;
        std::memcpy(&p,unit.data+0x80/4,12);
        Word(u+0x180)=view.armies[0];
        Call(0x532a30,{},{db});
        Call(0x532bf0,{0,plan.map.w,0,0,db},{plan.map.h});
        for (U pos=Word(db+4);pos!=Word(db+8);pos+=4)
            if (Word(pos)) tree::Original::InitMasks(tree::Ptr(Word(pos)));
        U entry[2]{};
        tree::Box bounds{{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}};
        Call(0x532830,{0x100,u,0,0,P(entry)},{db,P(&bounds)});
        U visual[0x150/4]{};
        float current[]{p.x,p.y,p.z,1,0,0,0,1,0,0,0,1,1,1,1};
        std::memcpy(visual+0x114/4,current,sizeof current);
        Word(u+0x2c)=P(visual);
        camera32::Camera cam;
        Aim(cam,p);
        U slots[12]{},camera[]{P(slots),P(&cam)};
        slots[2]=P(reinterpret_cast<void*>(GetCamera));
        slots[11]=P(reinterpret_cast<void*>(CameraMode));
        widget[0x130/4]=P(slots);
        widget[0x134/4]=P(camera);
        U event[15]{5,0,0x424c0000,0x42840000,0,0,1,0,8,P(widget),0,0,0,0,14};
        std::memcpy(view.data+0x510/4,&p,12);
        if (!box) Call(0xab4ff0,{v+0x51c,u});
        Word(v+0x528)=event[2];Word(v+0x52c)=event[3];
        Verify(Call(0xc223f0,{0,P(widget)},{P(event)})&255);
        U drag=Call(0x98d560);
        Verify(drag && Call(0x98d570)==1 && widget[0x884/4]==drag+4);
        if (box) {
            event[0]=1;event[2]=floats::Bits(710);event[3]=floats::Bits(540);
            Call(0xc0fe40,{0,drag},{P(event)});
            Verify(Word(0x18ed4a8)==1);
        }
        event[0]=7;event[8]=0;
        Call(0xc0f470,{0,drag},{P(event)});
        Call(0x98d580,{},{P(event)});
        Verify(!Call(0x98d560) && !widget[0x884/4]);
        Call(0xab4ff0,{v+0x51c,0});
        std::memcpy(view.data+0x510/4,cursor,12);
        widget[0x130/4]=widget[0x134/4]=0;
        Word(u+0x2c)=0;
        Call(0x5328a0,{P(entry)});
        Call(0x532ae0,{},{db});
    }
    static inline bool reverseClick=false;
    static U __cdecl Option(const char* key,U value) {
        return !std::strcmp(key,"/reverserightclickmode")?reverseClick:Arg(key,value);
    }
    static void __thiscall Start(U* self,U delay,U once) {
        Verify(delay==250 && once==1 && self[1]==2 && !*reinterpret_cast<U*>(self[2]));
        ++*reinterpret_cast<U*>(self[2]);
    }
    static void __thiscall Stop(U* self) {
        auto& count=*reinterpret_cast<U*>(self[2]);
        Verify(count==self[1]);
        ++count;
    }
    static void __thiscall PlaySound(void*,U* name) {
        auto* audio=reinterpret_cast<Feedback*>(Word(Word(0x18f0c20)+0x20));
        audio->Play(reinterpret_cast<const char*>(name[1]));
    }
    void operator()(U send,U sim,U produced,U product,const Plan& plan,U beat) const {
        auto queue=Word(produced+0x75c);
        Verify(queue && Word(queue+16)==Word(queue+20));
        script32::State ui;
        local32::Driver driver(send,1);
        driver.Set(beat,0,1);
        usercmd32::Database db(0);
        db.data[0]=command;
        orders32::Unit unit;
        unit.Init(Word(produced+0x198));
        orders32::SelectionView view(db,driver);
        usercmd32::Queue q(unit.Address());
        unit.data[0xc/4]=view.Address();
        unit.data[0x1ac/4]=product;
        unit.data[0x680/4]=q.Address();
        std::memcpy(unit.data+0x80/4,reinterpret_cast<void*>(produced+0xb0),12);
        orders32::InitSnapshot(unit);
        unitmap32::DB<1> map;
        map.nodes[0].key=Word(produced+0x198);
        map.nodes[0].value=unit.Address();
        view.data[0x60/4]=P(map.head);
        view.data[0x64/4]=1;
        view.data[0x28/4]=P(ui.wrapper);
        view.data[0x30/4]=Word(sim+0x8cc);
        view.inner[1]=Word(sim+0x8d0);
        view.armies[0]=Word(Word(sim+0x938))+8; // IArmy subobject
        std::memcpy(view.data+0x510/4,cursor,12);
        U controller[16]{};
        controller[0x30/4]=P(ui.wrapper);
        U previous=Word(0x18ca5d0);
        Word(0x18ca5d0)=P(controller);
        Verify(!ui.Run(productView));
        orders32::Attach(ui,unit,"tank");
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        Call(0xab6d80,{0,unit.Address()},{produced+0x2f8,0});
        Call(0xab7120,{0,unit.Address()},{beat});
        Verify(*reinterpret_cast<std::uint8_t*>(unit.Address()+0x6bc)==1);
        if (grouped) {
            Verify(orders32::RestoreGroups(view,{{Word(produced+0x198),"release"}}));
            Verify(unit.data[0x694/4]==1);
            console32::TempArgs args;
            args.Push("UI_ApplySelectionSet");
            args.Push("release");
            Call(0xa33cc0,{},{P(&args)});
        }
        Feedback feedback{gamepad};
        U sound[9]{},world[0x900/4]{},formation[32]{},event[15]{5};
        U* widget=world+0x28/4;
        blueprint32::Get(P(ui.wrapper),widget+8,"world");
        view.data[0x50c/4]=1;view.data[0x524/4]=~0u;
        event[2]=0x424c0000;event[3]=0x42840000;
        U slots[6]{},count=0;
        U accept[]{P(slots),1,P(&count)},other[]{P(slots),2,P(&count)};
        slots[4]=P(reinterpret_cast<void*>(Start));slots[5]=P(reinterpret_cast<void*>(Stop));
        widget[0x87c/4]=P(accept);widget[0x880/4]=P(other);
        event[0]=gamepad?13:5;event[6]=gamepad?0:context?3:1;
        event[8]=gamepad?1:context?33:9;event[9]=P(widget);event[14]=gamepad?4:14;
        Call(0x9c5d40,{0,0,0,0,P(formation)});
        view.data[0x41c/4]=P(formation);
        formation[0x38/4]=~0u;
        formation[0x44/4]=formation[0x54/4]=0x3f800000;
        formation[0x58/4]=0x3f000000;
        sound[7]=P(reinterpret_cast<void*>(PlaySound));sound[8]=P(&feedback);
        world[0x7d0/4]=view.Address();
        world[0x8e0/4]=0x100;
        U oldSound=Word(0x18f0c20),oldWorld=Word(0x18f3b28),oldSim=Word(0x18ca52c);
        Word(0x18f0c20)=P(sound);Word(0x18f3b28)=P(world);Word(0x18ca52c)=sim;
        reverseClick=reverse;
        // Use the precomputed world cursor. The fixture owns no OS window.
        auto& skipProjection=*reinterpret_cast<std::uint8_t*>(0x18f3b25);
        auto oldProjection=skipProjection;
        auto& joystick=*reinterpret_cast<std::uint8_t*>(0x18ca540);
        auto previousJoystick=joystick;
        skipProjection=1;
        if (pointer) {
            Verify(!ui.Run("startSelection()"));
            joystick=0;
            count=1;
            PickProduct(widget,view,unit,plan);
            Verify(count==3 && view.Selected(Word(produced+0x198)));
            count=0;
        }
        joystick=gamepad;
        Verify(!ui.Run(Setup()));
        Verify(view.Selected(Word(produced+0x198)));
        Verify((Call(0xc223f0,{0,P(widget)},{P(event)})&255) && !db.Find(command));
        event[8]=gamepad?0:context?32:8;
        Verify((Call(0xc223f0,{0,P(widget)},{P(event)})&255)==U(gamepad || !context));
        auto* order=widget+(gamepad?0x3d0:context?0x1f0:0x190)/4;
        Verify(order[0]==1 && order[1]==1);
        if (context) {
            Verify(!db.Find(command) && count==1);
            event[0]=gamepad?16:7;event[8]=0;
            Verify((Call(0xc223f0,{0,P(widget)},{P(event)})&255)==U(gamepad) && count==3);
        } else Verify(!count);
        feedback.Check();
        joystick=previousJoystick;
        skipProjection=oldProjection;
        if (pointer && context) Call(0x9f1f60,{0,P(widget+0x190/4)});
        Call(0x9f1f60,{0,P(order)});
        Call(0x9c2560,{P(formation)});
        blueprint32::Release(widget+8);
        Word(0x18f0c20)=oldSound;Word(0x18f3b28)=oldWorld;Word(0x18ca52c)=oldSim;
        reverseClick=false;
        U predicted=db.Find(command);
        Verify(predicted && q.Last()==predicted && (Call(0xaa6b70,{},{predicted,unit.Address()})&255));
        U kind=Call(0xaa6880,{0,0,0,0,0,predicted});
        Verify(kind==(reverse?2u:4u));
        Show(command);Show(kind);
        Verify(!ui.Run("check()"));
        Verify(Word(queue+16)==Word(queue+20));
        orders32::ReleaseSnapshot(unit);
        orders32::Detach(unit);
        Word(0x18ca5d0)=previous;
    }
};
static void PlayClick(const Plan& d) { FollowProduct(d,Input(d)); }
} // namespace freshproduction

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace freshproduction;
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(false);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    for (U init:{0x10863d0,0x10863f0,0x1086410}) Call(init);
    Prepare();
    orders32::RegisterUserForms();
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll ? GetProcAddress(dll,"D3DXMatrixMultiply") : nullptr;
    auto inverse=dll ? GetProcAddress(dll,"D3DXMatrixInverse") : nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    Call(0x9c5d40,{0,0,0,0,0x18ed4a0});
    HookJump(0x41f790,reinterpret_cast<void*>(Input::Option));
    Cases(argc,argv,[](const Plan& d) {
        PlayClick(d);
        Verify(!taskcounts32::Count(0x4f5660) && watch32::Empty());
    });
    Call(0x9c2560,{0x18ed4a0});
    FreeLibrary(dll);
    FinishSpawn();
    for (U fini:{0x10b95f0,0x10b95e0,0x10b95d0}) Call(fini);
    Call(0x10a3aa0);Call(0x10a3a90);
    Call(0x10be800);
    cmd32::ReleaseCommand();
}
