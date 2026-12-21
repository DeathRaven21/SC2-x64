#include "../src/moho/EffectBlueprint.h"
#include "blueprint_catalog.h"

template<class T> static void Test(int n) {
    catalogtest::Driver<T> driver;
    catalogtest::Run(driver,n,true,"effectser64.tmp");
}
int main(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    Moho::EFX_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    Test<Moho::REmitterBlueprint>(n);
    Test<Moho::RTrailBlueprint>(n);
    Test<Moho::RBeamBlueprint>(n);
}
