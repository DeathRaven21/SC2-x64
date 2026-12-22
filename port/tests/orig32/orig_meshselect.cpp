#include "bvser.h"
#include "console.h"
#include "sim_unit_map.h"
#include "../meshselect_fixture.h"

namespace meshselect {
using bvser32::Word;
struct Original {
    U view[0x550/4]{},sim[0xb40/4]{},selection=P(view)+0x4cc;
    U users[5][0x1c4/4]{},entities[4][0x290/4]{};
    U mesh[0x70/4]{},lods[2][14]{},sets[5][13]{};
    unitmap32::DB<4> db;
    explicit Original(Plan p) {
        if (!p.i) for (auto* name:commands) {
            auto* cmd=console32::FindCommand(name);
            Check(cmd);
            std::printf(" %s %s",cmd->name,cmd->help);
        }
        Word(0x18ca63c)=p.Session()?P(view):0;
        Word(0x18ca52c)=P(sim);
        Word(P(sim)+0x9cc)=P(&db);
        Word(P(sim)+0xae8)=Word(P(sim)+0xaec)=P(sim)+0xae8;
        Word(P(mesh)+0x64)=P(lods);
        Word(P(mesh)+0x68)=P(lods+p.Lods());
        for (U j=0;j<5;++j)
            stats32::Init(*reinterpret_cast<stats32::Text*>(sets[j]+1),names[j]);
        lods[0][11]=lods[1][11]=P(sets);
        lods[0][12]=P(sets+p.Sets());
        lods[1][12]=P(sets+5);
        Call(0x9c5d40,{0,0,0,0,selection});
        U out[3]{};
        for (U j=0;j<4;++j) {
            U e=P(entities[j]);
            Word(e)=0x1375a6c;
            Word(e+0x1a4)=P(sim);
            Word(e+0x60)=Word(e+0x64)=e+0x60;
            Word(e+0x78)=p.Model(j)?P(mesh):0;
            Word(e+0x180)=98;
            Word(e+0x188)=p.Show(j)?256:0;
            db.nodes[j].key=p.Id(j);
            db.nodes[j].value=e;
            users[j][0]=j==2?0x139f18c:0x13a094c;
            users[j][0x1c0/4]=0x13a09e4;
            users[j][0x1a8/4]=p.Id(j);
            if (p.Select(j)) Call(0x9c5d70,{0,0,0,0,P(out)},{selection,P(users[j])});
        }
        if (p.Expired()) {
            Call(0x9c5d70,{0,0,0,0,P(out)},{selection,P(users[4])});
            Word(Word(Word(selection+4)+8)+0x10)=0;
            users[4][2]=0;
        }
    }
    ~Original() {
        U out[2]{},sentinel=Word(selection+4);
        Call(0x9c7590,{0,0,0,0,selection,P(out)},{Word(sentinel),sentinel});
        Call(0xbbc8a0,{},{sentinel});
        for (auto& set:sets) Call(0x4034a0,{0,P(set+1)});
        Word(0x18ca63c)=Word(0x18ca52c)=0;
    }
    void Execute(const char* s) {
        console32::ExecuteCommand(s);
        std::printf(" %u",Word(selection+8));
        for (auto& e:entities)
            State(Word(P(e)+0x180),Word(P(e)+0x188)&256,Word(P(e)+0x64)!=P(e)+0x60);
    }
};
} // namespace meshselect
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    console32::SetupCommands();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(meshselect::Log));
    Call(0x108ad60);Call(0x108ada0);
    int rc=meshselect::Run<meshselect::Original>(argc>1?std::atoi(argv[1]):512);
    Call(0x10bc790);Call(0x10bc760);
    for (auto* name:meshselect::commands) meshselect::Check(!console32::FindCommand(name));
    console32::FinishCommands();
    return rc;
}
