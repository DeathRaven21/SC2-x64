#include "world_view.h"
#include "../worldclump_fixture.h"

namespace worldselect {
// The offline host supplies just the label and checkbox storage. The
// original grouping, weak sets and all scene state transitions run intact.
struct ClumpTest : Original {
    using Original::Original;
    script32::State ui;
    U front[16]{},back[16]{};
    bool dispatched=false;
    void CheckLinks(bool active) {
        for (U i:{0u,1u}) {
            U sentinel=view.Address()+0x10+16*i,link=0x18f4ef8+16*i;
            U head=active?link:sentinel,owner=active?sentinel:link;
            CheckClump(Word(sentinel)==head && Word(sentinel+4)==head);
            CheckClump(Word(link)==owner && Word(link+4)==owner);
        }
    }
    static auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    static bool __cdecl Changing(U endMode) { Show(5000+(endMode&255));return false; }
    static void __thiscall Event(U widget,U event) {
        CheckClump((Word(event)==21)==bool(Byte(widget+0x84)));
        Show(6000+Word(widget+4));Show(Word(event));
    }
    static inline U refreshes=0,polls=0,sample=0;
    static void __cdecl UpdateWidget() { ++refreshes; }
    static U __thiscall Width(U,U index) { CheckClump(!index);return 800; }
    static U __thiscall Height(U,U index) { CheckClump(!index);return 600; }
    static U __cdecl Device() {
        static U vt[8]{0,0,0,0,0,0,P(reinterpret_cast<void*>(Width)),P(reinterpret_cast<void*>(Height))};
        static U object=P(vt);
        return P(&object);
    }
    static U __thiscall Controller(U) {
        static U pad[32]{},one=P(pad),frame[5]{0,0,0,P(&one),P(&one)+4};
        Byte(P(pad)+0x1b)=static_cast<unsigned char>(++polls==1?255-sample:sample);
        return P(frame);
    }
    static void __cdecl Hide(U scene) { Show(scene==Word(0x18f4e2c)?4010:4020); }
    static void __thiscall Destroy(U* control,U) {
        if (control[1]) Show(3000+control[1]);
    }
    static void __stdcall Create(U group) {
        static U vt=P(reinterpret_cast<void*>(Destroy)),widgets[20][2][48];
        U id=Word(group+0x1c);
        CheckClump(id<20);
        auto& pair=widgets[id];
        std::memset(pair,0,sizeof pair);
        pair[0][0]=pair[1][0]=P(&vt);
        pair[0][1]=id;
        Word(group+0x10)=P(pair[0]);
        Word(group+0x14)=P(pair[1]);
        Show(1000+id);
    }
    static void __stdcall Refresh(U group) {
        Show(2000+Word(group+0x1c));
        Show(Call(0xc16410,{},{group}));
    }
    void Init(U i) {
        dispatched=(i&1)!=0;
        for (U offset:{0x10u,0x20u}) {
            U head=view.Address()+offset;
            Word(head)=Word(head+4)=head;
        }
        CheckClump(Call(0xa68420)==0x18f9694);
        CheckClump(Call(0xc14c30)==0x18f4ef0 && Call(0xc14d60)==0x18f4f00);
        U first=Word(0x18f9698);
        CheckClump(Word(0x18f969c)==first+8 && Word(first)==0x18f4ef0 && Word(first+4)==0x18f4f00);
        CheckLinks(false);
        Call(0xa685b0);
        Call(0xa685b0);
        CheckLinks(true);
        Call(0xa685c0);
        CheckLinks(false);
        Call(0xa685b0);
        CheckLinks(true);
        Call(0xc17f10);
        Word(0x18f4e2c)=Word(0x18f4e30)=0;
        Word(0x18f4e34)=0x10100;Word(0x18f4e38)=1;
        Word(0x18ca648)=P(reinterpret_cast<void*>(Changing));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Byte(0x151de62)=!(i%2);
        front[9]=(i&1)+((i>>1&1)<<8);
        back[9]=(i>>2&1)+((i>>3&1)<<8);
        view.data[0x28/4]=P(ui.wrapper);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        CheckClump(!ui.Run("a={};b={};c={}"));
        const char* name=Personality(i);
        U* text=view.army+0x16c/4;
        std::memcpy(text+1,name,std::strlen(name)+1);
        text[5]=U(std::strlen(name));text[6]=15;
        for (U j=0;j<3;++j) {
            U u=units[j].Address();
            Word(u+0x1ac)=Call(0x5b6f60,{0,view.data[0x30/4]},{Category(i,j)});
            Word(u+0x180)=(i%11==10 && !j)?0:P(view.army);
            Byte(u+0x15c)=(i>>(j+2))&1;
            Byte(u+0x15d)=(i>>(j+5))&1;
            if (j!=2) Word(u+0x678)=units[2].Address()+8;
            orders32::Attach(ui,units[j],j==0?"a":j==1?"b":"c");
            Show(Call(0xc16e50,{0,0,0,0,u})&255);
        }
        CheckClump(ui.Top()==1);
        Call(0x426690,{},{ui.Get(),1});
    }
    void Enable(U i) {
        CheckClump(!ui.Run("UIEnableStrategicView(true); UIIssuedCommand{}"));
        Summary();
        Word(0x18f4e2c)=P(front);
        Word(0x18f4e30)=P(back);
        CheckClump(!ui.Run("UIEnableStrategicView(true)"));
        if (i%4==2) Call(0xc17a80);
        if (i%8==7) CheckClump(!ui.Run("UIEnableStrategicView(false)"));
    }
    void Created(U index) {
        if (dispatched) {
            U listener=Word(view.Address()+0x10)-4;
            CheckClump(Word(Word(listener))==0xc14b10);
            Call(0xc14b10,{0,listener},{units[index].Address()});
        } else Call(0xc17510,{0,units[index].Address()});
    }
    void Issue(U mask) { CheckClump(!ui.Run(issued[mask])); }
    void Expire(U index) {
        U& head=units[index].data[2];
        while (head) {
            U link=head;
            head=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Remove(U index) {
        if (dispatched) {
            U listener=Word(view.Address()+0x20)-4;
            CheckClump(Word(Word(listener))==0xc14ba0);
            Call(0xc14ba0,{0,listener},{units[index].Address()});
        } else Call(0xc17630,{},{units[index].Address()});
    }
    void Summary() {
        Show(Byte(0x18f4e34)+2*Byte(0x18f4e35)+4*Byte(0x18f4e36)+
             8*Byte(P(front)+0x24)+16*Byte(P(back)+0x24));
        U begin=Word(0x18f4e14),end=Word(0x18f4e18);
        Show((end-begin)/0x40);
        for (U g=begin;g!=end;g+=0x40) {
            Show(Word(g+0x1c));Show(Word(g+0x20)!=0);Show(Byte(g+12));
            Show(Call(0xc16410,{},{g}));Show(Word(g+8));
            for (auto& u:units) Show(Call(0xc161f0,{g},{u.Address()})&255);
            for (U other=begin;other!=end;other+=0x40) {
                Show(Call(0xc160e0,{},{g,other,0})&255);
                Show(Call(0xc160e0,{},{g,other,1})&255);
            }
        }
        CheckClump(ui.Top()==0);
    }
    void ReportPick() {
        U mask=0,head=Word(Selection()+4);
        for (U p=Word(head);p!=head;Call(0x74dd60,{0,0,P(&p)})) {
            U unit=Word(p+16)-8;
            for (U j=0;j<3;++j) if (units[j].Address()==unit) mask|=1u<<j;
        }
        Show(mask);
        for (U g=Word(0x18f4e14);g!=Word(0x18f4e18);g+=0x40) {
            Show(Call(0xc16220,{},{g})&255);
            Show(Byte(Word(g+0x10)+0x84));
        }
    }
    void Pick(U i) {
        U begin=Word(0x18f4e14),end=Word(0x18f4e18);
        if (begin==end) return;
        U first=Word(begin+0x1c),last=Word(end-0x40+0x1c);
        auto& gamepad=Byte(0x18ca540);
        gamepad=i&1;
        ReportPick();
        Call(0xc16d00,{0,0,0,0,0,first},{0});ReportPick();
        Call(0xc16d00,{0,0,0,0,0,last},{1});ReportPick();
        gamepad^=1;
        Call(0xc176c0,{},{Selection()});ReportPick();
        gamepad^=1;
        Call(0xc16d50,{0,0,0,0,0,0x18f4e10},{first});ReportPick();
        Call(0xc176c0,{},{Selection()});ReportPick();
        Call(0xc16d00,{0,0,0,0,0,999},{1});ReportPick();
        Call(0xc16d00,{0,0,0,0,0,999},{0});ReportPick();
        U j=0;
        for (U g=begin;g!=end;g+=0x40) {
            auto next=Place(i,j++);
            Word(g+0x28)=next.x;Word(g+0x2c)=next.y;Byte(g+12)=next.visible;
            Word(Word(g+0x10)+0x9c)=next.hover;
        }
        for (U x:{0u,20u,61u,710u,805u}) {
            U nearest=Call(0xc177a0,{},{x,x>650?600u:x==61?80u:0u});
            Show(nearest?Word(nearest+0x1c):0);
        }
        Call(0xc16d80,{},{0x18f4e10});ReportPick();
        refreshes=0;
        Call(0xc16e00);
        Call(0xc16e00);
        Show(refreshes);
        for (U g=begin;g!=end;g+=0x40) Show(Word(Word(g+0x10)+0x9c));
        U input[32]{},source[16]{},slots[2]{0,P(reinterpret_cast<void*>(Controller))},device=P(slots);
        U event[16]{},widget=Word(begin+0x10);
        event[8]=(i&2)?1:0;
        Word(widget+0x50)=first;
        source[0x3c/4]=P(input);
        Word(0x18ebfe4)=P(source);Word(0x18f3234)=P(&device);
        polls=0;sample=Trigger(i);
        Show(Call(0xc179d0,{},{widget,P(event),0,0,0,0,0,0,15})&255);
        Show(polls);ReportPick();
        Word(0x18ebfe4)=Word(0x18f3234)=0;
        gamepad=0;
    }
    void End() {
        if (!dispatched) Call(0xa685c0);
        Call(0xc14e00);
        Call(0xc14cd0);
        CheckLinks(false);
        CheckClump(Word(0x18f4ef4)==0x13ae4dc && Word(0x18f4f04)==0x13ae4e4);
        Call(0xa68520);
        CheckClump(!Word(0x18f9698) && !Word(0x18f969c) && !Word(0x18f96a0));
        CheckClump(!script32::Load(ui.Get(),"return false","@test"));
        CheckClump(!Call(0xececf0,{},{ui.Get(),0,1,0}));
        Call(0xc17df0,{P(ui.wrapper)});
        Call(0x426690,{},{ui.Get(),1});
        Call(0xc17a80);
        Summary();
        Call(0xc17f30);
        for (auto& unit:units) orders32::Detach(unit);
        Word(0x18ca66c)=Word(0x18f4e2c)=Word(0x18f4e30)=0;
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    Call(0xb661b0);
    clients::Init();
    for (auto init:{0x1066560,0xc17af0,0xc17d90}) Call(init);
    HookJump(0x4332a0,reinterpret_cast<void*>(worldselect::ClumpTest::Device));
    HookJump(0xc14f00,reinterpret_cast<void*>(worldselect::ClumpTest::Create));
    HookJump(0xc15de0,reinterpret_cast<void*>(worldselect::ClumpTest::Refresh));
    HookJump(0xb11c10,reinterpret_cast<void*>(worldselect::ClumpTest::Event));
    HookJump(0xb10f60,reinterpret_cast<void*>(worldselect::ClumpTest::UpdateWidget));
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(worldselect::strategicUnits);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::CheckStrategy<worldselect::ClumpTest>(catalog.rules,argc>1?std::atoi(argv[1]):1024);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
