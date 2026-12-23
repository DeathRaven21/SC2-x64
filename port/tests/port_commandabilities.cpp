#include "commandabilities_fixture.h"
#include "../src/moho/HudAbilityList.h"
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace commandabilities {
using namespace Moho;
namespace cmd=ui::command;

UnitAbilityInfo Make(const Data& v) {
    UnitAbilityInfo a;
    a.mBlueprint=reinterpret_cast<RAbilityBlueprint*>(std::uintptr_t(v.bp));
    a.mCommandTask=reinterpret_cast<CCommandTask*>(std::uintptr_t(v.task));
    a.mActivationTick=v.activation;
    a.mCooldownTick=v.cooldown;
    a.mState=EAbilityStateType(v.state);
    a.mEnabled=v.enabled;
    a.mActivated=v.active;
    a.mName=v.name;
    return a;
}
void Entry(const UnitAbilityInfo& a) {
    Record(U(std::uintptr_t(a.mBlueprint)),a.mActivationTick,a.mCooldownTick,int(a.mState),
           a.mEnabled,a.mActivated,a.mName.c_str(),U(std::uintptr_t(a.mCommandTask)));
}
struct Native {
    cmd::Abilities list;
    void Append(const Data& v) { cmd::Append(list,Make(v)); }
    void Insert(const Data& v,U pos,U alias,U size) {
        auto a=Make(v);
        auto out=cmd::Insert(list,pos,alias<size?list[alias]:a);
        Check(out==list.begin()+pos);
    }
    void Erase(U first,U last) {
        auto out=cmd::Erase(list,first,last);
        Check(out==list.begin()+first);
    }
    void Show() const {
        std::printf(" [%u/%u]",U(list.size()),U(list.capacity()));
        for (const auto& a:list) Entry(a);
    }
    void Release(bool) {
        cmd::Abilities().swap(list);
        Check(list.empty() && !list.capacity());
    }
    void Raw(U n,const Data& one,const Data& two) {
        auto a=Make(one),b=Make(two);
        std::allocator<UnitAbilityInfo> alloc;
        auto* first=alloc.allocate(n*2+1);
        auto* end=std::uninitialized_fill_n(first,n,a);
        auto* dest=std::uninitialized_copy(first,end,end);
        Check(end==first+n && dest==end+n);
        std::allocator_traits<decltype(alloc)>::construct(alloc,dest,b);
        Entry(*dest);
        if (n) {
            first->mName+="!";
            Check(end->mName==a.mName);
            Entry(*first);
            Entry(*end);
        }
        auto* out=std::copy_backward(first,end,end+1);
        Check(out==first+1);
        Entry(*end);
        std::fill(first,end,b);
        Entry(*first);
        std::destroy(first,dest+1);
        alloc.deallocate(first,n*2+1);
    }
    void Names(U i,U remove) {
        cmd::Ids ids(7);
        for (U k=0;k<7;++k) ids[k].mName=Data(i+k%5).name;
        auto out=cmd::Erase(ids,remove);
        Check(out==ids.begin()+remove);
        std::vector<std::string> names;
        for (auto& id:ids) {
            names.push_back(id.mName);
            std::printf(" |%s",id.mName.c_str());
        }
        for (auto& key:{Data(i+remove).name,Data(i+1).name,std::string("HUNKER"),std::string()})
            std::printf(" %d",int(cmd::Find(names,key.c_str())));
    }
};
void Limits() {
    constexpr auto max=cmd::maxAbilities;
    Check(cmd::NewCapacity(max-1,max-1)==max && cmd::NewCapacity(10,12)==12);
    try { (void)cmd::NewCapacity(max,max);Check(false); }
    catch (const std::length_error& ex) { Check(std::string(ex.what())=="vector<T> too long"); }
}
} // namespace commandabilities

int main(int argc,char** argv) {
    using namespace commandabilities;
    Limits();
    return Run<Native>(argc,argv);
}
