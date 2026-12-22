#include "../src/moho/AiTeamVector.h"
#include "../src/moho/SimArmy.h"
#include "teamvector_fixture.h"

namespace teamvector {
using namespace Moho;
using Team=AiSkirmishTeamManager;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
static Army armies[7];
inline float Scalar(U raw) {
    float value;
    std::memcpy(&value,&raw,4);
    return value;
}
template<bool Alert> struct Native {
    using Entry=std::conditional_t<Alert,Team::Alert,Team::Target>;
    std::vector<Entry> v;
    Native(U n,U seed) {
        Resize(n);
        for (U i=0;i<n;++i) {
            U s=seed+3*i;
            auto& row=v[i];
            if constexpr (Alert) {
                row.army=Value(s,0);
                row.position={Scalar(Float(s,1)),Scalar(Float(s,2)),Scalar(Float(s,3))};
                row.expiry=Value(s,4);
                row.priority=Scalar(Float(s,5));row.magnitude=Scalar(Float(s,6));
                row.air=s&1;
            } else {
                row.army=s%8?armies+s%8-1:nullptr;
                row.threat=std::int16_t(Value(s,1));
                row.distance=Scalar(Float(s,2));row.score=Scalar(Float(s,3));
            }
        }
    }
    void Reserve(U n) { ReserveTeamEntries(v,n); }
    void Insert(U at,U count,U src) { InsertTeamEntries(v,at,count,v[src]); }
    void Assign(const Native& other) { v=other.v; }
    void Append(U src) { AppendTeamEntry(v,v[src]); }
    void Resize(U n) {
        if (n>v.size()) InsertTeamEntries(v,v.size(),n-v.size(),Entry{});
        else v.resize(n);
    }
    void Trace() const {
        Show(U(v.size()));Show(U(v.capacity()));
        for (auto& row:v) {
            if constexpr (Alert) {
                Show(row.army);sticmd::Raw(&row.position,12);Show(row.expiry);
                sticmd::Raw(&row.priority,4);sticmd::Raw(&row.magnitude,4);Show(row.air);
            } else {
                Show(row.army?U(static_cast<Army*>(row.army)-armies)+1:0);
                Show(std::uint16_t(row.threat));
                sticmd::Raw(&row.distance,4);sticmd::Raw(&row.score,4);
            }
        }
    }
    static void Limits() {
        Native d(1,0);
        constexpr U limit=Alert?0x07ffffffu:0x0fffffffu;
        for (bool grow:{false,true}) {
            try {
                if (grow) d.Insert(0,limit,0);
                else d.Reserve(limit+1);
                std::abort();
            } catch (const std::length_error& e) {
                Check(std::string(e.what())=="vector<T> too long" && d.v.size()==1);
            }
        }
    }
};
} // namespace teamvector

int main(int argc,char** argv) { return teamvector::Cases<teamvector::Native>(argc,argv); }
