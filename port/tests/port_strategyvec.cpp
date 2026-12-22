#include "../src/moho/AiStrategyVector.h"
#include "../src/moho/AiDefenseArchive.h"
#include "../src/moho/AiStrategyPoints.h"
#include "strategyvec_fixture.h"

namespace strategyvec {
using namespace Moho;
static AiSkirmishDefensivePoint points[7];
static float Scalar(U raw) {
    float result;
    std::memcpy(&result,&raw,4);
    return result;
}
template<Kind kind> struct Native {
    using Entry=std::conditional_t<kind==Defense,AiSkirmishDefensivePoint*,
        std::conditional_t<kind==Intel,AiSkirmishIntelData,strategy_vector::Evaluation>>;
    std::vector<Entry> v;
    Native(U n,U seed) {
        Resize(n);
        for (U i=0;i<n;++i) {
            auto& item=v[i];
            U s=seed+3*i;
            if constexpr (kind==Defense) item=s%8 ? points+s%8-1:nullptr;
            else if constexpr (kind==Intel) {
                item.mRadar=Value(s,1);
                item.mSonar=Value(s,2);
                item.mLOS=Value(s,3);
                item.mPosition={Scalar(Float(s,4)),Scalar(Float(s,5)),Scalar(Float(s,6))};
            } else {
                item.position={Scalar(Float(s,0)),Scalar(Float(s,1)),Scalar(Float(s,2))};
                item.priority=Scalar(Float(s,3));
                item.distance=Scalar(Float(s,4));
                item.threat=Scalar(Float(s,5));
            }
        }
    }
    Native(const Native& src) { Assign(src); }
    void Reserve(U n) { strategy_vector::Reserve(v,n); }
    void Assign(const Native& src) { strategy_vector::Assign(v,src.v); }
    void Insert(U at,U count,U from) { strategy_vector::Insert(v,at,count,v[from]); }
    void Append(U from) { strategy_vector::Append(v,v[from]); }
    void Resize(U n) {
        gpg::RTYPE_Of<std::vector<Entry>>()->IsIndexed()->SetCount(&v,n);
        Check(v.size()==n);
    }
    void Trace() const {
        Show(U(v.size()));Show(U(v.capacity()));
        for (const auto& item:v) {
            if constexpr (kind==Defense) Show(item?U(item-points+1):0);
            else if constexpr (kind==Intel) {
                Show(item.mRadar);Show(item.mSonar);Show(item.mLOS);
                sticmd::Raw(&item.mPosition,12);
            } else sticmd::Raw(&item,24);
        }
    }
    static void Limits() {
        constexpr U limit=0xffffffffu/gpg::VectorSlotBytes<Entry>;
        Native row(1,1);
        Check(gpg::RVectorType<Entry>::CheckCount(limit)==limit);
        for (U i=0;i<3;++i) {
            try {
                if (i==0) row.Reserve(limit+1);
                else if (i==1) row.Insert(0,limit,0);
                else row.Resize(limit+1);
                Check(false);
            } catch (const std::length_error& e) {
                Check(std::string(e.what())=="vector<T> too long" && row.v.size()==1);
            }
        }
    }
};
} // namespace strategyvec
int main(int argc,char** argv) {
    Moho::STRATEGY_RegisterDefenses();
    Moho::STRATEGY_RegisterPoints();
    gpg::SER_RunHelpers();
    return strategyvec::Cases<strategyvec::Native>(argc,argv);
}
