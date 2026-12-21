#include "sti_entity_support.h"
#include "blueprint_types.h"
#include "unit_command.h"
#include "command_vectors.h"
#include "../sticommand_fixture.h"

namespace sticmd {
using cmd32::Vector;
struct Constant {
    U values[7],entity;
    reftest::Text data;
};
struct alignas(8) Variable {
    Vector entities;
    U type,target[10],pad;
    Vector cells;
    U extra[5];
    ~Variable() {
        cells.Reset(0x605a70);
        entities.Reset(0x605ae0);
    }
};
static_assert(sizeof(Constant)==60 && sizeof(Variable)==120);

struct Original : sti32::EntitySetup {
    script32::State vm;
    U fixed,changing;
    Original() {
        cmd32::RegisterCommand();
        cmd32::RegisterVectors();
        for (U f:{0x106b810,0x106b830,0x106b200,0x106b220,0x106b260,0x106b280,0xb661b0}) Call(f);
        fixed=bptest::Describe(0x153cf88,60);
        changing=bptest::Describe(0x153cfb4,120);
    }
    ~Original() {
        for (U t:{fixed,changing}) bptest::ReleaseType(t);
        for (U f:{0x10a3050,0x10a2ff0,0x10a2fc0,0x10a2f60,0x10a3b30,0x10a3ad0}) Call(f);
        cmd32::ReleaseVectors();
        cmd32::ReleaseCommand();
    }
    void Trace(Constant& c,Variable& v) {
        Raw(c.values,28);
        Check(!c.entity || c.entity==P(entity));
        Show(c.entity!=0);
        Payload(reftest::Data(c.data),c.data.size);
        Show(v.type);
        Raw(v.target,40);
        for (auto* x:{&v.entities,&v.cells}) {
            Show(x->size());
            for (U i=0;i<x->size();++i) Show((*x)[i]);
        }
        Raw(v.extra,20);
    }
    void Save(FILE* f,U i,const Sample& s) {
        cmd32::Command cmd(s.type);
        U* x=cmd.values;
        x[0]=s.id;
        x[14]=s.formation;
        std::memcpy(x+15,s.pose,20);
        x[20]=s.entity ? P(entity):0;
        std::memcpy(x+4,s.target,40);
        std::memcpy(x+28,s.extra,16);
        auto& cells=*reinterpret_cast<Vector*>(x+22);
        cells.Resize(true,s.cells);
        for (U j=0;j<s.cells;++j) cells[j]=Value(i,j);
        if (i%9) {
            blueprint32::Run(vm,Script(i));
            blueprint32::Get(P(vm.wrapper),x+32,"payload");
        }
        Constant c{};
        Variable v{};
        Check(Call(0x602fc0,{P(x),0,0,0,P(&c)})==P(&c));
        Check(Call(0x603270,{0,0,0,0,0,P(x)},{P(&v)})==P(&v));
        Trace(c,v);
        v.entities.Resize(false,s.ids);
        for (U j=0;j<s.ids;++j) v.entities[j]=Value(i,j+13);
        v.extra[4]=s.tag;

        Constant source{},copy{};
        Check(Call(0x7f75b0,{P(&c),P(&source)})==P(&source));
        std::memcpy(source.values+2,s.pose,sizeof s.pose);
        Call(0x7f9100,{0,P(&copy)},{P(&source)});
        Trace(copy,v);
        Check(Call(0x7f88c0,{P(&source),0,0,0,P(&copy)})==P(&copy));
        Trace(copy,v);
        Call(0x7f99e0,{0,0,0,0,P(&copy)});
        Call(0x7f99e0,{0,0,0,0,P(&source)});
        Check(!copy.data.size && !source.data.size);
        Call(0x7f9100,{},{P(&c)});

        bvser32::Writer a(f);
        Bind(a);
        if (i%3==0) {
            a.Write(fixed,&c);
            a.Write(changing,&v);
        } else {
            Call(0x603020,{},{P(&a),P(&c),0,0});
            Call(0x603340,{},{P(&a),P(&v),0,0});
        }
        U owner[2]{};
        Check(Call(0x604b30,{P(&c.entity),P(&a)},{P(owner)})==P(&a));
    }
    void Load(FILE* f,U i) {
        Constant c{};
        Variable v{};
        Call(0x602f70,{P(&c)});
        Call(0x6031f0,{P(&v)});
        Trace(c,v);
        c.values[0]=~i;
        v.entities.Resize(false,5);
        v.cells.Resize(true,4);
        bvser32::Reader a(f);
        Bind(a);
        if (i%3==0) {
            a.Read(fixed,&c);
            a.Read(changing,&v);
        } else {
            if (i%3==1) Call(0x603010,{},{P(&a),P(&c),0,0});
            else Call(0x6043a0,{P(&c)},{P(&a),0});
            Call(0x603330,{},{P(&a),P(&v),0,0});
        }
        U owner[2]{},bp=~0u;
        Check(Call(0x604b20,{P(owner),P(&a),0,0,0,P(&bp)})==P(&a));
        Check(c.values[0]==~i && c.entity==bp);
        Trace(c,v);
    }
};
} // namespace sticmd

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return sticmd::Cases<sticmd::Original>(argc>1?std::atoi(argv[1]):256,"sticommand32.tmp");
}
