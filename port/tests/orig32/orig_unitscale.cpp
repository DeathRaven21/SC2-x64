#include "anipose.h"
#include "console.h"
#include "script_state.h"
#include "../unitscale_fixture.h"

namespace unitscale {
using scm32::Word;
struct Original {
    U data[0xb70/4]{},sim=P(data),view[0x550/4]{},controller[16]{};
    U users[2][0x200/4]{},models[2][0x60/4]{},defs[2][10]{};
    U mesh[18]{},lod[14]{},first=P(lod);
    U units[2][0x840/4]{},actor[6]{};
    U slots[2][6]{},head[6]{},nodes[2][6]{},db[3]{0,P(head),2};
    U sentinel[7]{},selection[2][7]{};
    scm32::Resource source;
    script32::State vm;
    console32::Handler handler{0,[](U,const char* s) { Message(s); }};
    static U __thiscall AsUnit(U p) { return p; }
    static U __thiscall NotUnit(U) { return 0; }
    static void Start() {
        scm32::Prepare();
        Call(0x1098220);
        console32::PrepareOutput();
        Call(0x417a30);
        Call(0x420030);
        for (U f:{0x108ab50,0x108abc0,0x108ac30,0x108aca0}) Call(f);
        auto* step=console32::FindCommand("ren_ScaleStep");
        Check(step);
        std::printf("%s %s %08x\n",step->name,step->help,Word(0x15267e4));
    }
    static void Finish() {
        for (U f:{0x10bc6f0,0x10bc680,0x10bc610,0x10bc580}) Call(f);
        Check(!console32::FindCommand("ren_ScaleStep"));
        for (auto name:names) {
            console32::TempText key(name);
            Check(!Call(0x861f70,{},{P(&key)}));
        }
        console32::FinishCommands();
    }
    explicit Original(const Plan& p) {
        Check(source.Load("test.scm"));
        Check(!vm.Run(setup));
        Word(0x18ca654)=controller[12]=view[0x28/4]=P(vm.wrapper);
        Word(0x18ca5d0)=P(controller);
        Word(0x18ca63c)=p.Connected()?P(view):0;
        Word(sim+0x9cc)=P(db);
        head[0]=head[1]=P(nodes);
        head[2]=P(nodes+1);
        head[5]=0x101;
        sentinel[0]=sentinel[1]=sentinel[2]=P(sentinel);
        sentinel[6]=0x101;
        view[0x4d0/4]=P(sentinel);
        view[0x4d4/4]=p.Count();
        mesh[0x30/4]=P(&first);
        mesh[0x34/4]=P(&first+1);
        lod[0x24/4]=source.mesh;
        lod[0x28/4]=P(source.handle.control);
        Call(0x712180,{},{P(actor)});
        // Give the starting actor a real pose. The default constructor
        // leaves its +0x80 bone count unset until a mesh is assigned.
        pose32::Pose initial(source,.75f);
        Call(0x5ee3f0,{0,actor[0]},{initial.p});
        slots[0][5]=P(reinterpret_cast<void*>(AsUnit));
        slots[1][5]=P(reinterpret_cast<void*>(NotUnit));
        for (U j=0;j<2;++j) {
            units[j][0]=P(slots[j]);
            units[j][0x82c/4]=P(actor);
            nodes[j][0]=P(head);
            nodes[j][1]=j?P(nodes):P(head);
            nodes[j][2]=j?P(head):P(nodes+1);
            nodes[j][3]=p.Id(j);
            nodes[j][4]=P(units[j]);
            users[j][0x2c/4]=P(models[j]);
            users[j][0x1a8/4]=p.Id(j);
            users[j][0x1ac/4]=P(defs[j]);
            stats32::Init(*reinterpret_cast<stats32::Text*>(defs[j]+2),p.Name(j));
            models[j][0x20/4]=P(mesh);
            models[j][0x38/4]=Bits(p.Scale(j));
            models[j][0x3c/4]=Bits(3.f);
            models[j][0x40/4]=Bits(-4.f);
            if (j<p.Count()) {
                auto* node=selection[j];
                node[0]=node[2]=P(sentinel);
                node[1]=sentinel[2];
                node[3]=P(users[j]);
                node[4]=P(users[j])+8;
                if (!j) sentinel[0]=sentinel[1]=P(node);
                else selection[0][2]=P(node);
                sentinel[2]=P(node);
            }
        }
        handler.Add();
    }
    ~Original() {
        handler.Remove();
        Word(0x18ca654)=Word(0x18ca5d0)=Word(0x18ca63c)=0;
        for (auto& bp:defs) Call(0x4034a0,{0,P(bp+2)});
        Call(0x712270,{},{P(actor)});
        Check(source.handle.control->strong==1);
        source.Drop();
    }
    void Step(const char* text) {
        console32::ExecuteCommand(text);
        std::printf(" %08x",Word(0x15267e4));
    }
    void Execute(U i,const char* value) {
        console32::TempText key(names[i]);
        U cmd=Call(0x861f70,{},{P(&key)});
        Check(cmd && !(Word(cmd+8)&255));
        console32::TempArgs args;
        args.Push(names[i]);
        if (value) args.Push(value);
        Call(0x861f20,{0,cmd},{sim,P(&args),0,0,0});
        for (auto& m:models) Axes(m[0x38/4],m[0x3c/4],m[0x40/4]);
        U pose=actor[0];
        Check(pose32::Count(pose)==(Word(pose+0x38)-Word(pose+0x34))/100);
        Actor(Word(pose+0x28),pose32::Count(pose),pose==actor[2],Word(pose)==source.mesh,Word(actor[1]+4));
        Check(!vm.Top());
    }
};
} // namespace unitscale
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return unitscale::Compare<unitscale::Original>(argc>1?std::atoi(argv[1]):512);
}
