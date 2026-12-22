#include "../src/moho/StrategicIconState.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/UserEntity.h"
#include "../src/moho/UserResearch.h"
#include "iconvector_fixture.h"

namespace iconvector {
using namespace Moho;
using namespace Moho::draw;
struct Layer {
    BatchTextureCache cache;
    IconTexture texture[5];
    UserEntity entities[4];
    UserArmy armies[3];
    StrategicIconLayer data;
    Layer() {
        for (U j=0;j<4;++j) {
            texture[j+1]=cache.Solid(j+1);
            entities[j].mId.value=j;
        }
        for (U j=0;j<3;++j) armies[j].mConstant.mIndex=j;
    }
    U Size() { return U(data.size()); }
    U Capacity() { return U(data.capacity()); }
    void Reserve(U count) { ReserveIcons(data,count); }
    void Alias(U at,U index) {
        auto& slot=InsertIcon(data,at,data[index]);
        Check(&slot==&data[at]);
    }
    void Insert(U at,const Input& v,bool) {
        auto& slot=InsertIcon(data,at,{
            entities[v.entity],armies[v.army],
            {floats::FromBits(v.pos[0]),floats::FromBits(v.pos[1]),floats::FromBits(v.pos[2])},
            texture[v.id[0]],texture[v.id[1]],texture[v.id[2]],nullptr,0,
            bool(v.bits&1),bool(v.bits&2),bool(v.bits&4),bool(v.bits&8),bool(v.bits&16)});
        Check(&slot==&data[at]);
    }
    void Erase(U first,U last) { EraseIcons(data,first,last); }
    void Clear() { EraseIcons(data,0,data.size()); }
    void Release() { StrategicIconLayer{}.swap(data); }
    static U Id(const IconTexture& tex) {
        return tex ? static_cast<const CD3DSolidBatchTexture&>(*tex).Color():0;
    }
    void Dump() {
        Print(Size()); Print(Capacity());
        for (auto& icon:data) {
            Input v{icon.entity.mId.value,U(icon.owner.mConstant.mIndex),
                    {floats::Bits(icon.position.x),floats::Bits(icon.position.y),floats::Bits(icon.position.z)},
                    {Id(icon.base),Id(icon.pause),Id(icon.stunned)},
                    U(icon.allied)|U(icon.paused)<<1|U(icon.isStunned)<<2|
                    U(icon.hideBase)<<3|U(icon.faded)<<4};
            Print(v);
        }
        for (U j=1;j<=4;++j) Print(U(texture[j].use_count()));
    }
};
} // namespace iconvector

int main(int argc,char** argv) {
    Moho::draw::StrategicIconLayer list;
    try { Moho::draw::ReserveIcons(list,0x4ec4ec5);std::abort(); }
    catch (const std::length_error& e) {
        iconvector::Check(!std::strcmp(e.what(),"vector<T> too long") && !list.capacity());
    }
    return iconvector::Run<iconvector::Layer>(argc,argv);
}
