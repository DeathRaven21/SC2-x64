#include "recon_target_host.h"
#include "influence_map.h"
#include "../neural_retreat_fixture.h"

namespace retreat {
using namespace platoon32;
struct Driver : reconTarget::Original {
    TrialData t;
    std::vector<std::uint16_t> elevation=std::vector<std::uint16_t>(257*257);
    std::vector<std::uint8_t> regions=std::vector<std::uint8_t>(256*256),costs=regions;
    struct Grid {
        std::uint16_t width=256,height=256;
        U pad=0,origin=0;
        const std::uint8_t* values;
        explicit Grid(const std::uint8_t* p):values(p) {}
    } region{regions.data()},cost{costs.data()};
    U r=P(&region),c=P(&cost),ptrs[16]{},paths[5]{0,P(ptrs),P(ptrs+8),P(ptrs+8),P(ptrs+16)},address=P(paths);
    U armies[2]{0,army};
    influence32::Map influence;
    U bases[3][0xc4/4]{};
    U defense[0x34/4]{},point=P(defense),taskData[0x1a8/4]{};
    rulecatalog::Tree tree;
    static U __thiscall Parse(void* catalog,category32::Category* out,const char* text) {
        auto& self=*static_cast<Driver*>(porder::Original::current);
        Check(!std::strcmp(text,"DEFENSE"));
        out->Init();out->helper=P(catalog);
        if (self.t.Defenses()) for (U i=2;i<N;++i) out->Add(32+i);
        return P(out);
    }
    explicit Driver(TrialData trial) : reconTarget::Original(trial.Scene()),t(trial) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        heights[0]=P(elevation.data());heights[1]=heights[2]=257;
        map[4]=map[5]=256;map[0x1534/4]=0;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+2);
        influence.Init(sim,army);
        if (t.Threat()) {
            auto pos=t.Base(1);
            auto cell=Call(0x82cf30,{0,0,0,0,influence.Value()},{P(&pos)});
            influence.ScoresAt(cell,1).observed[0]=15;
        }
        for (U i=0;i<3;++i) {
            auto pos=t.Base(i);
            bases[i][0x68/4]=t.Active(i);
            std::memcpy(bases[i]+0xa0/4,&pos,12);
            tree.Add(t.Name(i),bases[i]);
        }
        tree.Finish(P(strategy)+0x54);
        auto d=t.Defense();
        std::memcpy(defense+4,&d,12);defense[7]=t.Occupied();
        strategy[0x68/4]=P(&point);strategy[0x6c/4]=strategy[0x70/4]=P(&point)+4;
        Word(actor+0x738)=~0u;
        blueprint32::Run(vm,airOrder::script);
        scripttask32::Attach(vm,actor+8,"actor");
        for (int i=2;i<N;++i) {
            Word(units[i].Obj()+0x1b0)=army;
            auto p=t.DefenseUnit(i);
            std::memcpy(reinterpret_cast<void*>(units[i].Obj()+0xb0),&p,12);
            Point box[]={{p.x-.25f,p.y-.25f,p.z-.25f},{p.x+.25f,p.y+.25f,p.z+.25f}};
            space.Update(units[i].Entity(),&p,box);
        }
    }
    ~Driver() {
        Call(0x4fb400,{},{actor+8});
        influence.Reset();
    }
    void Query() {
        auto p=t.Sentinel(),o=t.Origin();
        Check(Call(0x963770,{},{P(strategy),P(&p),Bits(o.x),Bits(o.y),Bits(o.z)})==P(&p));
        Show(p);
    }
    using Role=TrialData::Role;
    void RunRetreat(Role role) {
        Query();
        bases[0][0x68/4]=0;
        Query();
        bases[0][0x68/4]=1;
        task=P(taskData);
        Word(task+0x1c)=platoon.Obj();Word(task+0x20)=sim;
        auto pos=t.Origin();
        std::memcpy(taskData+0x5c/4,&pos,12);
        Word(task+0x68)=Word(task+0x70)=Bits(8);Word(task+0x6c)=Bits(2);
        U off=role==Role::Land?4:0;
        Word(task+0x9c+off)=Bits(37.5f);Word(task+0x74)=1;
        Word(task+0x40)=t.Strategic()?P(strategy):0;
        auto& filter=*reinterpret_cast<Category*>(task+(role==Role::Air?0x158:role==Role::Land?0x140:0x130));
        filter.Init();if (t.Targets()) filter.Add(33);
        if (role==Role::Naval) {
            t.WaterGrid(regions.data(),costs.data(),elevation.data());
            Word(sim+0x92c)=P(&address);
            for (U i=0;i<8;++i) { ptrs[i]=P(&r);ptrs[i+8]=P(&c); }
            Word(actor+0x358)=3;Word(actor+0x35c)=4;
        }
        if (role==Role::Air) Call(0x8e5980,{0,0,0,0,0,task});
        else Call(role==Role::Land?0x8edf00:0x8f68a0,{0,task});
        Value(*reinterpret_cast<unsigned char*>(task+0x96+off));
        Value(Word(task+0xa0+off)==units[1].Obj()+4);
        if (role!=Role::Air) Value(Word(task+0x74)&255);
        Call(0x630860,{task+0xa0+off,0,0,0,0});
        filter.Reset();
        blueprint32::Run(vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",blueprint32::Result(vm).c_str());
    }
};
} // namespace retreat
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=retreat::Cases<retreat::Driver>(argc>1?std::atoi(argv[1]):512);
    porder::Finish();
    return result;
}
