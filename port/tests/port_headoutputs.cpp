#include "headoutputs_fixture.h"

static void Inspect(const OutputContext& c,U owners) {
    Check(!c.cube && !c.face && !c.colors[1] && c.colors[0] && c.depth);
    Check(c.colors[0].use_count()==long(owners) && c.depth.use_count()==long(owners));
    Check(c.option28==~0u && c.option2c==~0u && !c.option30);
    Context(c.colors[0]->GetContext());
    Context(c.depth->GetContext());
}
static void Apply(U count) {
    DrawCommands9 commands(&d9);
    commands.Bind({surfaces,surfaces+1,{},surfaces+2});
    DisplayOutputs outputs;
    outputs.Initialize(&d9,count,commands);
    commands.Bind({});
    for (U i=0; i<count; ++i) {
        Check(&outputs.Get(i)==&std::as_const(outputs).Get(i));
        Inspect(outputs.Get(i),1);
        commands.Bind(ResolveSurfaces9(outputs.Get(i)));
    }
    outputs.Reset();
    std::putchar('|');
    OutputContext current;
    std::vector<IDXGISwapChain*> swaps;
    for (U i=0;i<count;++i) swaps.push_back(chains+i);
    outputs.Initialize(&d10,swaps,current);
    for (U i=0; i<count; ++i) {
        Check(&outputs.Get(i)==&std::as_const(outputs).Get(i));
        Inspect(outputs.Get(i),i==0 ? 2 : 1);
        DrawCommands10(&d10).Bind(ResolveViews10(outputs.Get(i)));
    }
    outputs.Reset();
    Inspect(current,1);
}
int main(int argc,char** argv) { return RunOutputs(argc>1 ? std::atoi(argv[1]) : 2000,Apply); }
