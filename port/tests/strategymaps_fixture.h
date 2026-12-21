#pragma once
#include "simarmy_fixture.h"
#include <map>

namespace strategymaps {
using simarmy::Require;
using simarmy::U;
using Counts=std::map<std::string,int>;
using Flags=std::map<std::string,bool>;
struct Sample {
    U i;
    template<class Map> Map Seed(FILE* file,bool flag) const {
        Map result;
        U n=(i+(flag ? 13:0))%29;
        if (file) std::fwrite(&n,4,1,file);
        for (U j=0;j<n;++j) {
            const U id=(7*j+i)%13;
            std::string name(id*3,char('a'+id));
            if (id==8) name[1]='\0';
            if (id==10) name[2]=char(0xe0);
            int value=int((i*19+j*7)%37)-18;
            if (id==4) value=-2147483647-1;
            if (id==11) value=2147483647;
            if (flag) value=(j+i)&1;
            if (file) {
                U length=U(name.size());
                std::fwrite(&length,4,1,file);
                std::fwrite(name.data(),1,length,file);
                std::fwrite(&value,flag?1:4,1,file);
            }
            result.emplace(std::move(name),value);
        }
        return result;
    }
    void Fill(FILE* file) const {
        std::rewind(file);
        Seed<Counts>(file,false);
        Seed<Flags>(file,true);
        std::rewind(file);
    }
};
} // namespace strategymaps
