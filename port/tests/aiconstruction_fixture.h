#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aiconstruction {
inline constexpr std::array<const char*,6> ids{"uu123","euc2","uc_uu","adap001","UC12","uef_uu_long_identifier"};
inline constexpr std::array<const char*,7> types{"Factory","Power","PowerGenerationTower","factory","Retry","Other","Missing"};
inline std::string Key(int trial,unsigned i) {
    return "unit-key-"+std::to_string((unsigned(trial)+i*5)%7);
}
inline std::string Import(int trial,int step) {
    std::string data;
    switch (step ? 5:trial%6) {
        case 0: data="nil"; break;
        case 1: data="{BuildingIdToType=false}"; break;
        case 2: data="{BuildingIdToType={UC12='Retry'},BuildingTypeToId=5}"; break;
        case 3: data="{BuildingIdToType={},BuildingTypeToId={}}"; break;
        default: {
            data="{BuildingIdToType={uu123='Factory',euc2='Factory',uc_uu='Power',"
                 "adap001='PowerGenerationTower',uc12='Other',uef_uu_long_identifier='PowerGenerationTower'},"
                 "BuildingTypeToId={";
            for (unsigned f=0;f<3+(trial%5u);++f) {
                if (trial&8) data+=std::string(1,char('Z'-f))+"=";
                data+="{Factory='"+std::string(ids[(trial+f)%6])+"',PowerGenerationTower='build_long_"+
                      std::to_string(50*trial+f)+"_id'},";
            }
            data+="}}";
        }
    }
    return "result='' function import(path) result=result..path return "+data+" end";
}
template<class Driver>
void Cases(int count) {
    for (int trial=0;trial<count;++trial) {
        Driver d(trial);
        for (unsigned i=0;i<ids.size();++i) std::printf("%u",d.Index(i));
        for (int step=0;step<3;++step) {
            auto path=d.Read(Import(trial,step));
            std::printf(" |%s %u %u %u %u %u ",path.c_str(),d.calls,d.Done(),d.Size(),d.Factions(),d.Count());
            for (auto* type:types) std::printf("%u",d.Find(type));
            for (unsigned j=0;j<d.Factions();++j) {
                auto f=d.Build("Factory",j),p=d.Build("PowerGenerationTower",j);
                std::printf(" %s:%s",f.c_str(),p.c_str());
            }
        }
        std::puts("");
    }
}
} // namespace aiconstruction
