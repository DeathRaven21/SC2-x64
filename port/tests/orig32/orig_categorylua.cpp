#include "entity_category.h"
#include "../categorylua_fixture.h"

namespace catlua {
using bvser32::Word;
struct Rules : rules32::Rules {
    blueprint32::Blueprint temp{};
    std::string name;
    char catalog;
    explicit Rules(char c) : rules32::Rules(0x70),catalog(c) {
        vt[7]=P(reinterpret_cast<void*>(AtOrdinal));
    }
    static U __thiscall AtOrdinal(Rules* self,int i) {
        self->name=Id(self->catalog,i);
        auto& id=self->temp.id;
        id.size=U(self->name.size());
        if (id.size<16) {
            id.capacity=15;
            std::memcpy(id.small,self->name.c_str(),id.size+1);
        } else {
            id.capacity=id.size;
            id.heap=self->name.data();
        }
        return P(&self->temp);
    }
};
struct Original {
    Rules a{'A'},b{'B'};
    Original() {
        Call(0x1066540);
        U previous=Word(0x18ca4c4);
        Check(Call(0x5d5240)==0x1577cd4 && Word(0x1577cd8)==previous+1);
        Call(0x106a3b0);
        Check(Word(0x1577cd8)==previous+2);
        Call(0x106b300);
        for (U i=0x106b320;i<0x106b370;i+=16) Call(i);
        for (U f=Word(0x1528288);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                        reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
    }
    static void Put(script32::State& vm,Rules& rules,const char* name,const std::vector<U>& ordinals) {
        category32::Category c{};
        c.Init();
        c.helper=P(&rules);
        for (U i:ordinals) c.Add(i);
        U result[5]{};
        Check(Call(0x5cfae0,{0,P(vm.wrapper)},{P(result),P(&c)})==P(result));
        c.Add(777);
        c.Reset();
        blueprint32::Set(vm.Get(),result,name);
        blueprint32::Release(result);
    }
    std::string CheckPair(const std::vector<U>& x,const std::vector<U>& y) {
        script32::State vm;
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()==1);
        Call(0x426690,{},{vm.Get(),1});
        Put(vm,a,"a",x);
        Put(vm,b,"b",y);
        Check(!vm.Top());
        blueprint32::Run(vm,script);
        return blueprint32::Result(vm);
    }
};
} // namespace catlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    return catlua::Run<catlua::Original>(argc,argv);
}
