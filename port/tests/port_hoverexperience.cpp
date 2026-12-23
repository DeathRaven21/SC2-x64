#include "hoverexperience_fixture.h"
#include "HoverExperience.h"
#include "LuaObject.h"
#include "ScriptState.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace hoverexperience {
using namespace Moho;
namespace xp=Moho::ui::hover;

struct FailingInput {
    int index;
    int operator*() const {
        if (index==3) throw std::bad_alloc();
        return 50+index;
    }
    bool operator!=(FailingInput other) const { return index!=other.index; }
    void operator++() { ++index; }
};

static void Limits() {
    xp::CheckGrowth(0x3ffffffbu,4);
    xp::CheckGrowth(0x3fffffffu,0);
    try {
        xp::CheckGrowth(0x3ffffffbu,5);
        Check(false);
    } catch (const std::length_error& e) {
        Check(!std::strcmp(e.what(),"list<T> too long"));
    }
    xp::Levels list{5,8,13};
    auto pos=std::next(list.begin());
    auto* address=&*pos;
    try {
        xp::Insert(list,pos,FailingInput{0},FailingInput{5});
        Check(false);
    } catch (const std::bad_alloc&) {
        Check(list==xp::Levels({5,8,13}) && &*std::next(list.begin())==address);
    }
}

struct NativeList {
    xp::Levels values;
    U Size() const { return U(values.size()); }
    auto At(U i) { Check(i<=Size());return std::next(values.begin(),i); }
    void Insert(U pos,int value) { xp::Insert(values,At(pos),value); }
    void Sort() { values.sort(); }
    void Swap(NativeList& other) { values.swap(other.values); }
    void Merge(NativeList& other) { xp::Merge(values,other.values); }
    void Splice(U pos,NativeList& source,U first,U n) {
        xp::Splice(values,At(pos),source.values,source.At(first),source.At(first+n));
    }
    void Copy(U pos,NativeList& source,U first,U n) {
        xp::Insert(values,At(pos),source.At(first),source.At(first+n));
    }
    void Erase(U pos) {
        auto it=At(pos);
        auto next=it==values.end()?values.begin():std::next(it);
        Check(xp::Erase(values,it)==next);
    }
    void Clear() { values.clear(); }
    void Print(Identity& ids) {
        for (auto& value:values) ids.Item(reinterpret_cast<std::uintptr_t>(&value),value);
    }
};

struct Native {
    ScriptState vm;
    LuaObject module;
    Native() {
        Check(!vm.Run(script,"@hoverexperience"));
        lua_getglobal(vm.Get(),"module");
        module=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
    }
    std::array<U,3> Read(const char* key,U points) {
        auto rank=xp::Experience(module,key,points);
        Check(!lua_gettop(vm.Get()));
        return {rank.level,rank.lower,rank.upper};
    }
};
} // namespace hoverexperience

int main(int argc,char** argv) {
    hoverexperience::Limits();
    return hoverexperience::Run<hoverexperience::NativeList,hoverexperience::Native>(argc,argv);
}
