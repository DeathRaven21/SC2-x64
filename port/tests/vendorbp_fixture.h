#pragma once
#include "blueprint_vm.h"
#include "blueprint_catalog.h"

namespace vendorbp {
void Setup();
void Archive(int count);
void Finish();
std::string Apply(bptest::Environment&,int kind);

inline std::string Input(int i) {
    if (i%5==0) return "{}";
    std::string record="{DisplayName='Vendor "+std::to_string(i)+"',Icon='/textures/vendor/icon-long.dds',";
    record+="BlueprintId='item"+std::to_string(i)+"',Source='vendor.bp',";
    if (i%3==2) {
        for (const char* key:{"CostumeItems","WeaponItems"}) {
            record+=std::string(key)+"={";
            for (int j=0;j<(i%13);++j) record+="'long item name "+std::to_string(j)+"',";
            record+="},";
        }
    } else {
        record+=i%3==0 ? "CostumeSet='itemset'," : "WeaponLabel='weapon-01',";
        record+="Price="+std::to_string(i-140)+".375,";
    }
    return record+"}";
}

inline int Run(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]) : 384;
    Setup();
    {
        bptest::Environment env;
        for (int i=0;i<n;++i) {
            env.Synthetic(Input(i));
            bptest::Print(Apply(env,i%3),false);
        }
    }
    Archive(n/3);
    Finish();
    return 0;
}
}
