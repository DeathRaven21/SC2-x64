#include "StrategicClumps.h"
#include "strategicclumps_fixture.h"

namespace strategicclumps {
using namespace Moho;
struct Native {
    UserEntity raw[targets];
    StrategicClumpList groups;
    U Size() { return U(groups.size()); }
    U Capacity() { return U(groups.capacity()); }
    WeakLink* Head(U i) { return raw[i].mWeakHead; }
    WeakLink* Next(WeakLink* link) { return link->mNext; }
    const WeakLink* Link(U row,U i) {
        auto& members=groups[row].units;
        auto it=members.find(raw+i);
        return it==members.end()?nullptr:&it->second;
    }
    U Mask(const StrategicClump& group) {
        U mask=0;
        for (auto& [key,ref]:group.units) {
            U id=U(key-raw);
            Check(id<targets && (!ref.Get() || ref.Get()==key));
            mask|=(ref.Get()?0x101u:1u)<<id;
        }
        return mask;
    }
    U Row(U i) { return Mask(groups[i]); }
    void Layout() {
        for (auto& group:groups) {
            U id=group.id;
            Put(id);
            Check(group.visible==bool(id&1) && group.builder==raw+id%targets);
            Check(group.screenX==int(id*3) && group.screenY==-int(id));
        }
    }
    void Reserve(U n) { groups.reserve(SimVectorCount<64>(n)); }
    void Add(U id,U bits) {
        StrategicClump group{{},id};
        for (U i=0;i<targets;++i) if (bits&(1u<<i)) group.units.try_emplace(raw+i,raw+i);
        group.visible=id&1;
        group.builder=raw+id%targets;
        group.screenX=int(id*3);group.screenY=-int(id);
        InsertStrategicClump(groups,groups.size(),group);
    }
    void Insert(U pos,U source) {
        auto it=InsertStrategicClump(groups,pos,groups[source]);
        Check(it==groups.begin()+pos);
    }
    void Erase(U first,U last) {
        auto it=EraseStrategicClumps(groups,groups.begin()+first,groups.begin()+last);
        Check(it==groups.begin()+first);
    }
    void Expire(U i) { WEAK_InvalidateAll(raw[i].mWeakHead); }
    void Copy(U index) {
        auto first=groups.begin()+index;
        StrategicClumpList block(first,first+3);
        auto extra=block[0];
        for (auto& group:block) {
            Put(Mask(group));
            Put(group.id);
        }
        block.clear();
        Put(Mask(extra));
        Put(extra.id);
    }
    void Clear() {
        EraseStrategicClumps(groups,groups.begin(),groups.end());
        Check(groups.empty());
    }
    void Release() {
        StrategicClumpList{}.swap(groups);
        for (auto& unit:raw) Check(!unit.mWeakHead);
    }
};
void Limits() {
    Native owner;
    bool caught=false;
    try { owner.Reserve(0x4000000); }
    catch (const std::length_error& error) { caught=!std::strcmp(error.what(),"vector<T> too long"); }
    Check(caught && !owner.Capacity());
}
} // namespace strategicclumps
int main(int argc,char** argv) {
    strategicclumps::Limits();
    return strategicclumps::Run<strategicclumps::Native>(argc,argv);
}
