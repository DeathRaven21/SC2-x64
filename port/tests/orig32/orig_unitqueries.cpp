#include "user_queries.h"
#include "../unitqueries_fixture.h"

namespace worldselect {
struct Queries : QueryHost {
    using QueryHost::QueryHost;
    void Run(QueryCase p) {
        Begin(p);
        U actor=units[0].Address(),bp=Word(actor+0x1ac);
        for (U j=0;j<2;++j) {
            Word(actor+0x230+j*4)=p.State(j);
            Word(actor+0x2fc+j*4)=p.Id(j);
            Byte(bp+0xdc+j)=p.Size(j);
            Word(actor+0x258+j*4)=floats::Bits(p.Amount(j+9));
        }
        auto name=p.Name();
        Call(0x405770,{0,actor+0x2a0},{P(name.data()),U(name.size())});
        for (U j=0;j<9;++j) Word(actor+0x2d8+j*4)=floats::Bits(p.Amount(j));
        Script(queryScript);
        for (auto* key:{"shieldNow","shieldMax"}) {
            U object[5]{};
            blueprint32::Get(P(ui.wrapper),object,key);
            VerifyInput(object[1]==3);
            Show(object[2]);
            blueprint32::Release(object);
        }
        std::puts("");
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
        // At image startup the Unit form already has its virtual table.
        auto previous=bvser32::Word(0x18ca4c4);
        Call(0x108e4f0);
        if (bvser32::Word(0x1577f0c)!=0x13a0a90 || bvser32::Word(0x1577f10)!=previous+1 ||
            bvser32::Word(0x18ca4c4)!=previous+1) std::abort();
        for (auto start:{0x108e370,0x108e380,0x108e390,0x108e3a0}) Call(start);
        for (auto ctor:{0x108e280,0x108e330,0x108e340,0x108e360,0x108e410,0x108e420,0x108e470,0x108e480,0x108e4a0,0x108e4d0}) Call(ctor);
        worldselect::Data grids;
        for (unsigned i=0;i<n;++i) worldselect::Queries(grids,rules).Run({i});
    });
}
