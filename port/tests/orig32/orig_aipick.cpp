#include "platoon.h"
#include "spatial_entities.h"
#include "build_occupancy.h"
#include "../aipick_fixture.h"

namespace aipick {
using namespace platoon32;

struct Recon {
    struct Node {
        Node *left,*parent,*right;
        U weak[2],key,blip;
        unsigned char color=1,nil=0;
    };
    U vt=0x136722c,proxy=0;
    Node* head=&end;
    U size=count;
    U order[4]{0,P(ordered),P(ordered+count),P(ordered+count)};
    U ordered[count]{};
    Node nodes[count]{},end{};
    U blips[count][0x2d8/4]{};
    Recon() {
        // A lookup-only tree and the original blip vector at +0x10.
        end.nil=1;
        end.parent=end.left=nodes;
        end.right=nodes+count-1;
        for (U j=0;j<count;++j) {
            auto& node=nodes[j];
            node.key=Id(j);
            node.parent=j ? nodes+j-1:head;
            node.left=head;
            node.right=j+1==count ? head:nodes+j+1;
            ordered[j]=P(blips[count-1-j]);
        }
    }
};

struct Original {
    script32::State vm;
    World world;
    Brain self,enemy;
    Recon recon;
    occupancy::Spatial movement;
    spatial32::Space space{128,128};
    U other[0x308/4]{0x137c9bc};
    U enemies=1u<<army[1];
    U bp[4][0x938/4]{};
    entityset32::Set sets[4];
    category32::Category cats[4]{};
    unit32::Unit units[count];
    Platoon group;
    U squad=0;
    inline static Original* current=nullptr;
    static U __thiscall At(void*,U n) { return n>=32 && n<36 ? P(current->bp[n-32]):0; }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        enemy.Attach(vm,"other");
        world.sim.rules.vt[7]=P(reinterpret_cast<void*>(At));
        world.sim.data[0x8dc/4]=P(vm.wrapper);
        for (U k=0;k<2;++k) {
            U* a=k ? other:world.army;
            auto& b=k ? enemy:self;
            b.At(0x34)=P(a);
            b.At(0xcc)=P(&world.sim);
            a[2]=army[k];
            a[0x268/4]=P(&world.sim);
            a[0x26c/4]=P(&b);
            a[0x270/4]=P(&recon);
        }
        world.army[0x128/4]=P(&enemies);
        world.army[0x12c/4]=P(&enemies)+4;
        world.army[0x2f4/4]=P(sets);
        world.army[0x2f8/4]=world.army[0x2fc/4]=P(sets+4);
        world.army[0x300/4]=32;
        world.army[0x304/4]=35;
        for (auto& c:cats) {
            c.Init();
            c.helper=P(&world.sim.rules);
        }
        for (U j=0;j<4;++j) {
            bp[j][0x5c/4]=j+32;
            cats[0].Add(j+32);
            cats[j%2 ? 3:1].Add(j+32);
        }
        for (U j=0;j<count;++j) {
            U u=units[j].Obj();
            Word(u+0x198)=Id(j);
            Word(u+0x19c)=P(bp[j%4]);
            Word(u+0x1b0)=P(ArmyOf(j) ? other:world.army);
            if (!ArmyOf(j)) {
                Word(sets[j].end)=u+8;
                sets[j].end+=4;
            }
            space.Add(u+8,0x100);
        }
        entityset32::Set copied;
        Check(Call(0x62deb0,{P(sets),0,0,0,P(&copied)})==P(&copied));
        Check(copied.end==copied.start+4 && Word(copied.start)==units[0].Entity());
        group.Init(world,"name","ai","row");
        group.Attach(vm,"group");
        squad=group.Add(1,"row");
        group.Add(2,"row");
        for (U j=0;j<3;++j) Call(0x8421d0,{0,0,0,0,0,1},{group.Obj(),units[j].Obj()});
        PutCategory(vm,world.sim.rules,"all",{32,33,34,35});
        PutCategory(vm,world.sim.rules,"even",{32,34});
        PutCategory(vm,world.sim.rules,"empty",{});
        PutCategory(vm,world.sim.rules,"odd",{33,35});
        Check(!self.At(0x88));
        self.At(0x88)=self.At(0x8c)=Call(0xefe00e,{},{24*total});
        self.At(0x90)=self.At(0x88)+24*total;
        Check(!vm.Top());
    }
    ~Original() {
        for (auto& c:cats) c.Reset();
        for (auto& u:units) space.Remove(u.Entity());
        current=nullptr;
    }
    void Start(const occupancy::Query& sample,U i) {
        movement.Begin(sample);
        movement.Clear();
        movement.Fill(sample.mask,sample.area,sample.fill);
        world.sim.data[0x928/4]=movement.Object();
        for (U j=0;j<4;++j) {
            std::memcpy(bp[j]+0xdc/4,&sample.primary,16);
            std::memcpy(bp[j]+0xec/4,&sample.alternate,16);
            bp[j][0x520/4]=floats::Bits(Energy(i,j));
            bp[j][0x524/4]=floats::Bits(Mass(i,j));
            bp[j][0x8e4/4]=P(bp[j]);
            bp[j][0x8e8/4]=P(bp[j])+4*U(Armed(i,j));
        }
        for (U j=0;j<count;++j) {
            auto f=Flags(i,j);
            U u=units[j].Obj();
            Word(u+0x358)=2;
            Word(u+0x18c)=U((f&1) && (j!=0 || i%5==0))<<8 | U(bool(f&2))<<24;
            Word(u+0x31c)=f&4 ? 1<<19:0;
            Word(u+0x154)=f&8 ? 8:1;
            Word(u+0x1a8)=f&16 ? 256:0;
            auto p=Location(i,j);
            auto box=Bounds(p);
            space.Update(u+8,&p,&box);
            recon.nodes[j].blip=f&32 ? 0:P(recon.blips[j]);
            recon.blips[j][0x2cc/4]=f&32 ? 0:u+4;
        }
    }
    bool CanReach(U kind,V point) {
        Word(units[0].Obj()+0x358)=kind;
        return Call(0x8407b0,{},{squad,P(&point)})&255;
    }
    void Place(U i) {
        // QueryRadius reads the spatial database at +4. Layer queries use
        // the same space's masks and map, so join both original fixtures.
        std::memcpy(movement.storage.data()+1,space.grid,sizeof(space.grid));
        Word(units[0].Obj()+0x358)=i%7==0 ? i%10:2;
        self.At(0x38)=Enemy(i) ? P(other):0;
        self.At(0x8c)=self.At(0x88);
        for (U j=0;j<Amount(i);++j) {
            auto& v=choices[(i+j)%total];
            std::memcpy(reinterpret_cast<void*>(self.At(0x8c)),&v,sizeof v);
            self.At(0x8c)+=24;
        }
    }
    U Best(U how,U side,U cat) {
        V origin{};
        Call(0x840080,{0,0,0,0,P(&origin)},{squad});
        U unit=Call(0x62da50,{},{P(&self),how,side,P(cats+cat),P(&origin)});
        return unit ? Word(unit+0x198):0;
    }
    Vector Pick(U how,U side,U cat) {
        Vector out{};
        Check(Call(0x62e6d0,{0,P(&self)},{P(&out),group.Obj(),1,side,how,P(cats+cat),0,0})==P(&out));
        return out;
    }
    std::string Script(U i) {
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        return Result(vm);
    }
};
} // namespace aipick

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    platoon32::Register();
    spatial32::Prepare();
    for (auto f:{0x1067a50,0x107eb90,0x106ca10,0x106cc00,0x106d220}) Call(f);
    aibrain32::Describe();
    return aipick::Run<aipick::Original>(argc,argv);
}
