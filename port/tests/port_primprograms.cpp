#include "../src/moho/PrimPrograms.h"
#include "../src/moho/TextureVertex.h"
#include "prim_program_probe.h"
#include <algorithm>
using namespace program_test;

static Shaders shaders;
static Moho::PrimPrograms programs(shaders);

static void SelectAndPrint(const char* name) {
    programs.Select(name);
    std::printf("%s %d",programs.Name().c_str(),programs.Program());
    if (programs.Program()!=-1) {
        for (auto binding:programs.Current())
            std::printf(" %u/%u",binding.stages->front(),binding.sampler->front().state);
    }
    std::putchar('\n');
}

static void Copy(const std::uint16_t* in,std::uint16_t* out,unsigned n) {
    Check(std::copy(in,in+n,out)==out+n);
}

static void Sum(float a,float b,float c,float d) {
    floats::Print(Moho::TextureUV{a,b}+Moho::TextureUV{c,d});
}

#include "primprograms_script.inc"
int main(int argc,char** argv) {
    for (auto& [name,t]:programs.Techniques()) {
        std::printf("%s %s %s %d ",name.c_str(),t.state.c_str(),t.sampler.c_str(),t.program);
        for (auto& d:t.defines) std::printf("{%s=%s}",d.first.c_str(),d.second.c_str());
        std::putchar('\n');
    }
    Exercise(argc>1?std::atoi(argv[1]):1000);
}
