#include "pickupsort_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/CommandLoadUnits.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/GameSort.h"

namespace pickupsort {
using namespace Moho;
using Candidate=CUnitLoadUnits::Candidate;

struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char*) const override { return empty; }
};
struct Native {
    Rules rules;
    std::unique_ptr<RUnitBlueprint> bp[actors];
    Unit units[actors];
    Native() {
        for (U i=0;i<actors;++i) {
            bp[i]=std::make_unique<RUnitBlueprint>("cargo",&rules);
            units[i].mConstant.mBlueprint=bp[i].get();
        }
    }
    U Index(const Candidate& c) {
        auto* p=c.unit.Get();
        Check(p>=units && p<units+actors);
        return U(p-units);
    }
    void Dump(const std::vector<Candidate>& input,const std::vector<Candidate>& work) {
        U expected[actors]{};
        for (auto& c:input) ++expected[Index(c)];
        for (auto& c:work) {
            U id=Index(c);
            ++expected[id];
            Record(id,c.distanceSquared);
        }
        for (U i=0;i<actors;++i) {
            U count=0;
            for (auto* link=units[i].IUnit::mWeakHead;link;link=link->mNext) {
                Check(link->mOwner==&units[i].IUnit::mWeakHead && ++count<=expected[i]);
                auto isLink=[&](const Candidate& c) { return link==&c.unit; };
                Check(std::any_of(work.begin(),work.end(),isLink) ||
                      std::any_of(input.begin(),input.end(),isLink));
            }
            Check(count==expected[i]);
        }
    }
    void Exercise(const Trial& t) {
        for (U i=0;i<actors;++i) {
            auto& b=*bp[i];
            b.mSizeX=t.mass[i][0];b.mSizeY=t.mass[i][1];
            b.mSizeZ=t.mass[i][2];b.mAverageDensity=t.mass[i][3];
        }
        int n=int(t.size);
        std::vector<Candidate> input;
        for (int j=0;j<n;++j)
            input.emplace_back(units[t.items[j].index],t.items[j].distance);
        std::vector<Candidate> work=input;
        detail::GameSorter<Candidate*,std::less<>> sort{};
        if (n>=3) sort.Median(work.data(),work.data()+n/2,work.data()+n-1);
        Dump(input,work);
        work.clear();
        work.insert(work.end(),input.begin(),input.end());
        for (int j=n/2;j-->0;) sort.Sift(work.data(),j,n,work[j]);
        Dump(input,work);
        if (n>1) {
            auto tail=work.back();
            work.back()=work.front();
            sort.Sift(work.data(),0,n-1,tail);
        }
        Dump(input,work);
        for (int j=n-1;j>1;) {
            auto tail=work[--j];
            work[j]=work.front();
            sort.Sift(work.data(),0,j,tail);
        }
        Dump(input,work);
        work.clear();
        work.insert(work.end(),input.begin(),input.end());
        GameSort(work.begin(),work.end(),t.budget);
        Dump(input,work);
        work.emplace_back();
        auto result=std::copy_backward(work.begin(),work.end()-1,work.end());
        Check(result==work.begin()+1);
        for (auto it=result;it!=work.end();++it) Record(Index(*it),it->distanceSquared);
        input.clear();work.clear();
        for (auto& unit:units) Check(!unit.IUnit::mWeakHead);
    }
};
} // namespace pickupsort
int main(int argc,char** argv) { return pickupsort::Run<pickupsort::Native>(argc,argv); }
