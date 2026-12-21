#include "cmdr_host.h"
#include "spatial_entities.h"
#include "unit_weapon.h"
#include "influence_map.h"
#include "../cmdr_active_fixture.h"

namespace cmdr {
struct Active : Original {
    Battle s;
    U owner[0x320/4]{},foe[0x320/4]{0x137c9bc,0,1};
    U armies[3]{0,P(foe),P(owner)},bit=2;
    U visibility[21]{},recon=P(visibility);
    struct Node {
        U left,parent,right,id,level,flags,modifiers[3];
        stats32::Text name;
        std::uint8_t color,nil;
    } header{},nodes[4]{};
    static_assert(sizeof(Node)==0x44 && offsetof(Node,name)==0x24);
    std::vector<std::uint16_t> elevation=std::vector<std::uint16_t>(257*257);
    spatial32::Space space{256,256};
    influence32::Map influence;
    skirmres::Original local;
    rulecatalog::Tree counts;
    U attacker[0xb0/4]{0x1367f84},bp[0x3c0/4]{},nav[0x48/4]{};
    weaponunit32::Weapon weapon;
    U slot=weapon.Obj();
    cmdlist32::Immediate urgent;
    U observed=0;
    U abilities[4][0x38/4]{},definitions[4][0x300/4]{};

    static U __thiscall Seen(U obj,U) { return obj; }
    static U __thiscall Parse(void* catalog,category32::Category* out,const char* text) {
        Check(!std::strcmp(text,"ALLUNITS -AIR"));
        out->Init();out->helper=P(catalog);out->Add(33);
        return P(out);
    }
    static int Index(U map,Point p) { return int(Call(0x82cf30,{0,0,0,0,map},{P(&p)})); }
    explicit Active(Battle b) : Original(b.Job()),s(b) {
        std::memcpy(owner,world.army,sizeof(world.army));
        army=P(owner);
        brain[0x34/4]=army;
        platoon.At(0x128)=army;
        Word(actor+0x1b0)=army;
        owner[0x190/4]=s.Faction();owner[0x308/4]=Bits(100);
        owner[0x128/4]=P(&bit);owner[0x12c/4]=P(&bit)+4;
        owner[0x270/4]=P(&recon);
        visibility[19]=P(reinterpret_cast<void*>(Seen));
        heights[0]=P(elevation.data());heights[1]=heights[2]=257;
        map[4]=map[5]=256;map[0x1534/4]=0;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        Word(sim+0x928)=P(&space);
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        base[0x44/4]=local.m;
        counts.Add("uim0002",reinterpret_cast<void*>(s.Mode()==10?5:4));
        counts.Finish(P(base)+0x74);
        auto pos=s.Position();
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&pos,12);
        Word(actor+0x94)=Bits(s.Health());Word(actor+0x98)=Bits(100);
        Word(actor+0x308)=s.Mode()==15?3072:3050;
        if (s.State()>=0) Word(actor+0x318+(s.State()/32)*4)=1u<<(s.State()&31);
        Word(actor+0x358)=2;
        Word(actor+0x884)=s.Busy()?P(item):0;
        Word(actor+0x738)=s.Caps();
        Word(actor+0x72c)=Word(actor+0x730)=Bits(s.Range());
        Word(types[0].Obj()+0x658)=Bits(2);
        Word(actor+0x768)=P(nav);
        Word(actor+0x764)=P(&urgent);urgent.unit=actor;Word(actor+0x854)=P(&dispatch);
        Word(actor+0x5b8)=P(abilities);Word(actor+0x5bc)=P(abilities+4);
        header.left=header.parent=header.right=P(&header);header.nil=header.color=1;
        owner[0x284/4]=P(&header);
        for (int i=0;i<4;++i) {
            auto info=P(abilities[i]),bp=P(definitions[i]);
            Word(info)=0x1361d10;Word(info+4)=bp;
            Word(info+8)=Word(info+12)=~0u;
            Word(info+20)=s.Enabled(i);
            stats32::Init(At(bp+0x64),s.Ability(i));
            Word(bp+0x18c)=Bits(s.Energy(i));
            if (*s.Research(i)) {
                auto& node=nodes[i];
                node.left=node.right=P(&header);
                node.parent=header.right;node.id=i;node.flags=s.Unlocked(i)?2:0;
                stats32::Init(node.name,s.Research(i));
                if (i) nodes[i-1].right=P(&node);
                else header.left=header.parent=P(&node);
                header.right=P(&node);
                ++owner[0x288/4];
            }
        }
        blueprint32::Run(vm,actorScript);
        scripttask32::Attach(vm,actor+8,"actor");
        Word(actor+0x848)=P(attacker);
        attacker[0x40/4]=actor;
        attacker[0x90/4]=P(&slot);attacker[0x94/4]=P(&slot)+4;
        Call(0x5aa410,{0,0,0,0,P(bp)+0x288});
        Word(P(bp)+0x84)=6;Word(slot+0x48)=P(bp);Word(slot+0x54)=actor;Word(slot+0x7c)=1;

        auto enemy=units[1].Entity();
        Word(enemy+0x1a8)=P(foe);
        Word(enemy+0x184)=0;Word(enemy+0x14c)=1;
        auto v=s.Goal();
        std::memcpy(reinterpret_cast<void*>(enemy+0xa8),&v,12);
        if (s.Target()) {
            empty.Add(33);
            Point box[]={{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}};
            space.Add(enemy,0x100);space.Update(enemy,&v,box);
        }
        influence.Init(sim,army);
        influence.ScoresAt(Index(influence.Value(),pos),1).observed[6]=s.Threat();
        influence.ScoresAt(Index(influence.Value(),v),1).observed[3]=s.Land();
        Word(Word(platoon.At(0x38))+0x28)=1;
    }
    ~Active() {
        if (s.Target()) space.Remove(units[1].Entity());
        Call(0x5a7c20,{P(bp)+0x288});
        for (int i=0;i<4;++i) {
            stats32::Take(At(P(definitions[i])+0x64));
            if (*s.Research(i)) stats32::Take(nodes[i].name);
        }
        Call(0x4fb400,{},{actor+8});
        influence.Reset();
        army=P(world.army);platoon.At(0x128)=army;
        brain[0x34/4]=army;Word(actor+0x1b0)=army;
    }
    void Begin() {
        Word(root+0x40)=17;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x13851d0 && Word(task+0x40)==actor+4);
        auto squad=platoon.Get(1);
        Check(Word(squad+0x50)-Word(squad+0x4c)==40);
        Value(Word(task+0x50));
        std::printf("%s|%s|%s|%s\n",At(task+0x5c).c_str(),At(task+0x78).c_str(),
                    At(task+0x94).c_str(),At(task+0xb0).c_str());
        if (s.Current()) Call(0x630860,{task+0x48,0,0,0,units[1].Obj()});
        if (s.Removed()) {
            U link=Word(actor+4);
            while (link) {
                U next=Word(link+4);Word(link)=Word(link+4)=0;link=next;
            }
            Word(actor+4)=0;
        }
        Word(task+0x54)=s.Returning();
        if (s.Mode()==47) Word(task+0x24)=1;
    }
    void Next() {
        ++Word(sim+0x920);
        for (auto& node:nodes) node.flags=0;
        Word(actor+0x318)=Word(actor+0x31c)=0;
        if (s.Mode()==21) Word(actor+0x18c)|=256;
    }
    void Tick() {
        auto result=Call(0x8c7d30,{0,task});
        std::printf("[%s] ",At(platoon.Obj()+0x134).c_str());
        Value(result);Value(Word(task+0x24));
        for (int i=0;i<5;++i) Value(*reinterpret_cast<std::uint8_t*>(task+0x54+i));
        Value(Word(task+0x48)==units[1].Obj()+4);
        U top=Word(Word(root+12)+16);
        if (top==task) Value(0);
        else if (Word(top)==0x13853e8) Value(7);
        else { Check(Word(top)==0x13852a4);Value(32); }
        Trace();
        Value(urgent.values.Size()-observed);
        while (observed<urgent.values.Size()) {
            U command=urgent.values.At(observed++);
            blueprint32::Set(vm.Get(),reinterpret_cast<U*>(command+0x168),"data");
            blueprint32::Run(vm,"result=data.AbilityId");
            std::printf("%s ",blueprint32::Result(vm).c_str());
            Value(Word(command+0x9c));
            Value(Word(command+0xa0));
            Call(0x7f3070,{0,command},{1});
        }
        blueprint32::Run(vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",blueprint32::Result(vm).c_str());
        Check(!vm.Top());
    }
};
} // namespace cmdr
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    int result=cmdr::ActiveCases<cmdr::Active>(argc>1?std::atoi(argv[1]):576);
    porder::Finish();
    return result;
}
