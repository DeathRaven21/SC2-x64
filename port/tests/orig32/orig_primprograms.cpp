#include "prim_programs.h"
using namespace program32;

static void Entries(Technique* node) {
    if (node==batch.root) return;
    Entries(node->left);
    std::printf("%s %s %s %d ",node->name.c_str(),node->state.c_str(),node->sampler.c_str(),node->program);
    for (auto* d=node->defines.start;d!=node->defines.end;++d)
        std::printf("{%s=%s}",d->name.c_str(),d->value.c_str());
    std::putchar('\n');
    Entries(node->right);
}

static void SelectAndPrint(const char* name) {
    Select(name);
    std::printf("%s %d",batch.current.c_str(),batch.program);
    if (batch.program!=-1) {
        for (auto binding:batch.bindings)
            std::printf(" %u/%u",*binding.stages->start,*binding.sampler);
    }
    std::putchar('\n');
}

static void Copy(const std::uint16_t* in,std::uint16_t* out,unsigned n) {
    Check(Call(0x43f880,{0,P(in),P(in+n)},{P(out)})==P(out+n));
}

static void Sum(float a,float b,float c,float d) {
    prim32::UV left{a,b},right{c,d},out{};
    Check(Call(0x43fbb0,{0,P(&left)},{P(&out),P(&right)})==P(&out));
    floats::Print(out);
}

#include "../primprograms_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Prepare();
    U atlas[]{1024,1024};
    Create(atlas);
    Entries(batch.root->parent);
    Exercise(argc>1?std::atoi(argv[1]):1000);
    Destroy();
}
