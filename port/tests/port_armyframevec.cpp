#include "armyframevec_fixture.h"
#include "../src/moho/SimArmyFrameVector.h"

namespace armyframevec {
using namespace Moho;
struct Native {
    std::shared_ptr<U> owner=std::make_shared<U>(0);
    SSTIArmyConstantData c;
    SSTIArmyVariableData v;
    std::vector<SSTIArmyConstantData> constants;
    std::vector<SSTIArmyVariableData> variables;
    explicit Native(const Sample& s) {
        c.mIndex=s.i;c.mArmyName=s.name;c.mPlayerName="player";c.mCivilian=s.Flag(0);
        for (unsigned i=0;i<8;++i)
            if (s.Flag(i)) c.mGrids[i]=std::shared_ptr<CIntelGrid>(owner,nullptr);
        {
            SSTIArmyConstantData copies[]{c,c};
            for (auto& copy:copies) {
                Show(U(owner.use_count()));Show(copy.mIndex);
                Name(copy.mArmyName.c_str());Name(copy.mPlayerName.c_str());
                copy={};
            }
        }
        s.Economy(&v.mEconomy);
        v.mPersonality=s.name;
        v.mFaction=int(s.Value(33));
        v.mSets[1].Add(s.Value(23)%242);
        v.mCategories[0].mSet.Add(s.Value(29)%511);
        v.mPoint164.x=s.Number(40);
        v.mValues17C[1]=s.Number(47);
        if (s.Signals()) {
            std::memcpy(&v.mPoint164.x,&Sample::signal,4);
            std::memcpy(&v.mValues17C[1],&Sample::signal,4);
        }
        v.mAbilities.resize(s.Count());
        for (U i=0;i<s.Count();++i) {
            auto& a=v.mAbilities[i];
            a.mName=s.name;a.mActivationTick=int(s.Value(i));a.mRemainingUses=int(s.i+i);
        }
    }
    void Resize(U n) { ResizeArmyFrame(constants,n);ResizeArmyFrame(variables,n); }
    void Assign(U i) { constants[i]=c;variables[i]=v; }
    void Insert(U index,U count,U source) {
        InsertArmyFrame(constants,index,count,source==~0u ? c:constants[source]);
        InsertArmyFrame(variables,index,count,source==~0u ? v:variables[source]);
    }
    void Erase(U first,U last) {
        EraseArmyFrame(constants,first,last);
        EraseArmyFrame(variables,first,last);
    }
    void Trace() const {
        Check(constants.size()==variables.size());
        Show(U(constants.size()));Show(U(constants.capacity()));Show(U(variables.capacity()));
        Show(U(owner.use_count()));
        for (auto& item:constants) {
            Show(item.mIndex);Name(item.mArmyName.c_str());Name(item.mPlayerName.c_str());Show(item.mCivilian);
        }
        for (auto& item:variables) {
            Name(item.mPersonality.c_str());Show(U(item.mFaction));
            Show(Bits(item.mEconomy.mValues[0].mEnergy));
            Show(Bits(item.mPoint164.x));Show(Bits(item.mValues17C[1]));
            for (auto* set:{&item.mSets[1],&item.mCategories[0].mSet}) {
                Show(set->mFirstWord);Show(U(set->mWords.size()));
                for (auto word:set->mWords) Show(word);
            }
            Show(U(item.mAbilities.size()));
            for (auto& a:item.mAbilities) {
                Name(a.mName.c_str());Show(U(a.mActivationTick));Show(U(a.mRemainingUses));
            }
        }
    }
    template<class T> static void Limit() {
        T value;
        std::vector<T> items;
        try { InsertArmyFrame(items,0,0xffffffffu/ArmyFrameWidth(&value)+1,value); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long" && items.empty());
            return;
        }
        std::abort();
    }
    static void Limits() { Limit<SSTIArmyConstantData>();Limit<SSTIArmyVariableData>(); }
};
} // namespace armyframevec

int main(int argc,char** argv) {
    return armyframevec::Run<armyframevec::Native>(argc,argv);
}
