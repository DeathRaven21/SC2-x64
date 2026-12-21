#pragma once
#include "blueprint_vm.h"
#include "blueprint_catalog.h"

namespace platoonbp {
void Setup(bool binary);
std::string Apply(bptest::Environment& env);
void Archive(int n);
void Finish();

inline int Run(int argc,char** argv) {
    bool binary=bptest::InputMode(argc,argv);
    Setup(binary);
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    {
        bptest::Environment env;
        if (binary) {
            std::string path,kind;
            while (env.Next(path,kind)) {
                if (kind!="PlatoonBlueprint") return 3;
                bptest::Print(Apply(env),true);
            }
        } else {
            for (int i=0;i<n;++i) {
                std::string s="{BlueprintId='AirGroup"+std::to_string(i)+"',Description='Test',GlobalSquads={";
                for (int j=0;j<i%13;++j) {
                    if (j%4==0) s+="{},";
                    else {
                        s+="{Category='MOBILE AIR - EXPERIMENTAL',Squad='Attack',UnitMin="+
                            std::to_string(j-5)+",UnitMax="+std::to_string(i+19);
                        if (j%3) s+=",FormationName='Long formation name for "+std::to_string(i)+"'";
                        s+="},";
                    }
                }
                env.Synthetic(s+"}}");
                bptest::Print(Apply(env),false);
            }
        }
    }
    if (!binary) Archive(n);
    Finish();
    return 0;
}
} // namespace platoonbp
