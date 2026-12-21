#include "../src/moho/MeshBlueprint.h"
#include "blueprint_vector.h"
#include "meshsort_fixture.h"
#include "gpg/Sort.h"

namespace abilityvec {
using namespace Moho;
static void Text(std::string& s,U code,U i,bool fill) {
    if (fill) s=Label(code,i);
    Check(s==Label(code,i));
}
static void Sample(RMeshMaterialBlueprint& value,U code,bool fill) {
    if (fill) { value.mIndex=-int(code); value.mSetOrdinal=int(code+5); }
    Check(value.mIndex==-int(code) && value.mSetOrdinal==int(code+5));
    U i=0;
    for (auto* name:{
        &value.mDiffuseName,&value.mDiffuseSampler,&value.mNormalName,
        &value.mNormalSampler,&value.mMaskName,&value.mMaskSampler,
        &value.mTeamName,&value.mTeamSampler,&value.mRampName,
        &value.mRampSampler,&value.mDamageName,&value.mDamageSampler,
        &value.mDetailName,&value.mDetailSampler,&value.mEffectName,
        &value.mEffectSampler,&value.mShaderFile,&value.mShaderPrefix,
        &value.mShaderMacros,&value.mShaderState
    }) Text(*name,code,i++,fill);
}
static void Sample(RMaterialSetBlueprint&,U,bool);
template<class T> static void Children(std::vector<T>& items,U code,bool fill) {
    U n=code%3;
    if (fill) items.resize(n);
    Check(items.size()==n);
    for (U i=0;i<n;++i) Sample(items[i],code+1+i,fill);
}
void Sample(RMaterialSetBlueprint& value,U code,bool fill) {
    if (fill) { value.mIndex=-int(code); value.mOrdinal=int(code+6); }
    Check(value.mIndex==-int(code) && value.mOrdinal==int(code+6));
    Text(value.mName,code,0,fill);
    Children(value.mMaterials,code,fill);
}
static void Sample(RMeshBlueprintLOD& value,U code,bool fill) {
    Text(value.mMeshName,code,0,fill);
    if (fill) {
        value.mLODCutoff=code*.25f;
        value.mOrdinal=int(code+7);
        value.mLODReduceImmune=code%2;
    }
    Check(value.mLODCutoff==code*.25f && value.mOrdinal==int(code+7) && value.mLODReduceImmune==bool(code%2));
    Children(value.mMaterialSets,code,fill);
}
template<class T> struct SortOps {
    std::vector<T> data;
    explicit SortOps(U n) : data(n) {}
    static std::string& Name(T& t) {
        if constexpr (std::is_same_v<T,RMeshMaterialBlueprint>) return t.mDiffuseName;
        else return t.mName;
    }
    void Set(U i,int key,const std::string& label) {
        data[i].mIndex=key;
        Name(data[i])=label;
    }
    void Sort(int budget,bool pop) {
        auto less=[](const T& a,const T& b) { return a.mIndex<b.mIndex; };
        auto first=data.begin(),last=data.end();
        if (!pop) gpg::sort_detail::SortRange(first,last,budget,less);
        else {
            for (auto i=(last-first)/2;i>0;--i)
                gpg::sort_detail::AdjustHeap(first,i-1,last-first,std::move(first[i-1]),less);
            gpg::sort_detail::PopHeap(first,last,less);
        }
    }
    void Print(U j) {
        std::printf("%d:%s ",data[j].mIndex,Name(data[j]).c_str()+19);
    }
};
}
int main(int argc,char** argv) {
    using namespace abilityvec;
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 192;
    MESH_RegisterReflection();
    SortCases<SortOps<RMeshMaterialBlueprint>>(n/2);
    Cases<Driver<RMeshMaterialBlueprint,Sample>>(n,"meshvec64.tmp",0);
    SortCases<SortOps<RMaterialSetBlueprint>>(n/2);
    Cases<Driver<RMaterialSetBlueprint,Sample>>(n,"meshvec64.tmp",1);
    Cases<Driver<RMeshBlueprintLOD,Sample>>(n,"meshvec64.tmp",2);
}
