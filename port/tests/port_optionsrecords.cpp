#include "optionsrecords_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimVectorCount.h"
extern "C" {
#include <lua.h>
}

namespace optionsrecords {
using namespace Moho;
template<unsigned width,class Item> void InsertAt(std::vector<Item>& list,int pos,const Item& item) {
    if (list.size()==list.capacity()) list.reserve(SimVectorAppendCapacity<width>(list.size()));
    auto it=list.insert(list.begin()+pos,item);
    Check(it==list.begin()+pos);
}
struct Native {
    ScriptState vm;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    ui::Element elements[3];
    Native() { Check(!vm.Run(script,"@setup")); }
    void Insert(int pos,int id,int size) {
        OptionsMenu::Option option;
        option.key=Name(id);
        option.tooltip=Label(id);
        option.number=id;
        option.pending=id%3==1;
        lua_getglobal(vm.Get(),id%2?"stored":"absent");
        option.set=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        for (int j=0;j<size;++j) {
            int n=id*16+j;
            auto choice=OptionsMenu::Choice{Label(n),Name(n),n,n%2!=0};
            InsertAt<64>(option.choices,j%3==1?j:0,choice);
        }
        InsertAt<208>(menu.values,pos,option);
        OptionsMenu::KeyRow row{elements+id%3,elements+(id+1)%3,elements+(id+2)%3};
        InsertAt<12>(menu.keys,pos,row);
    }
    void Erase(int first,int last) {
        auto& v=menu.values;
        auto it=v.erase(v.begin()+first,v.begin()+last);
        Check(it==v.begin()+first);
    }
    void Dump() {
        std::printf(" %u/%u",unsigned(menu.values.capacity()),unsigned(menu.keys.capacity()));
        for (auto& row:menu.keys) std::printf(" %d%d%d",int(row.group-elements),int(row.binding-elements),
                                             int(row.action-elements));
        for (auto& opt:menu.values) {
            Item(opt.key.c_str(),opt.tooltip.c_str(),opt.number,opt.pending);
            std::printf(" %d",opt.set.Type());
            for (auto& c:opt.choices) Item(c.key.c_str(),c.text.c_str(),c.number,c.flag);
        }
    }
    void Reset() {
        std::vector<OptionsMenu::Option>().swap(menu.values);
        std::vector<OptionsMenu::KeyRow>().swap(menu.keys);
        Check(!lua_gettop(vm.Get()));
    }
};
template<unsigned width> void Limit() {
    using namespace Moho;
    try {
        SimVectorAppendCapacity<width>(0xffffffffu/width);
        Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
}
} // namespace optionsrecords
int main(int argc,char** argv) {
    using namespace optionsrecords;
    auto result=Run<Native>(argc,argv);
    Limit<64>();
    Limit<208>();
    Limit<12>();
    return result;
}
