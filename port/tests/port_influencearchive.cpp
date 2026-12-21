#include "influencearchive_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "gpg/Archive.h"
#include <stdexcept>
#include <windows.h>

namespace influencearchive {
using namespace gpg;
using namespace Moho;
static RType* types[10];

struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 10; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};

template<class T> void Resize(std::vector<T>& v,U count) {
    auto* index=RTYPE_Of<std::vector<T>>()->IsIndexed();
    index->SetCount(&v,count);
    Require(index->GetCount(&v)==int(count));
    if (count) {
        auto ref=index->SubscriptIndex(&v,int(count-1));
        Require(ref.mObj==&v.back() && ref.mType==RTYPE_Of<T>());
    }
}
static Scores At(InfluenceGrid& grid,U army) {
    return {grid.mObserved.at(army).mValues.data(),grid.mAssigned.at(army).mValues.data(),
            grid.mDecay.at(army).mValues.data()};
}

struct Native {
    Spec spec;
    RUnitBlueprint unit{"sample",&spec};
    Army army;
    static void Register() {
        INFLUENCE_RegisterArchive();
        INFLUENCE_RegisterArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        types[0]=bptest::Describe<CInfluenceMap>();
        types[1]=bptest::Describe<InfluenceMapEntry>();
        types[2]=bptest::Describe<SThreat>();
        types[3]=bptest::Describe<SDecay>();
        types[4]=bptest::Describe<InfluenceGrid>();
        types[5]=bptest::Describe<std::map<unsigned,int>>();
        types[6]=bptest::Describe<std::vector<InfluenceGrid>>();
        types[7]=bptest::Describe<std::map<unsigned,InfluenceMapEntry>>();
        types[8]=bptest::Describe<std::vector<SThreat>>();
        types[9]=bptest::Describe<std::vector<SDecay>>();
    }
    static void Finish() { Require(!RBlueprint::InstanceCount()); }
    static void Invalid(FILE* file) {
        std::shared_ptr<FILE> f(std::shared_ptr<FILE>{},file);
        for (int mode=0;mode<5;++mode) {
            CInfluenceMap m;
            m.mCount=1; m.mWidth=m.mHeight=1; m.mCellSize=32;
            m.mCells.resize(1);
            switch (mode) {
            case 0: m.mWidth=-1; break;
            case 1: m.mHeight=0; break;
            case 2: m.mCellSize=0; break;
            case 3: m.mCellSize=INT_MAX; m.mWidth=m.mCount=2; m.mCells.resize(2); break;
            case 4: m.mCount=m.mWidth=2; break;
            }
            std::rewind(file);
            { BinaryWriteArchive a(f); a.Write(types[0],&m,nullptr); }
            std::rewind(file);
            CInfluenceMap out;
            BinaryReadArchive a(f);
            try { a.Read(types[0],&out,nullptr); Require(false); }
            catch (const std::runtime_error& e) { Require(!std::strcmp(e.what(),"invalid influence map dimensions")); }
        }
    }

    void Init(CInfluenceMap& m,const Scenario& s,bool preset=false) {
        m.mArmy=s.HasOwner() ? &army:nullptr;
        m.mCount=int(s.Count()); m.mWidth=int(s.Width()); m.mHeight=int(s.Height()); m.mCellSize=int(s.CellSize());
        Resize(m.mCells,s.Count());
        for (auto& grid:m.mCells) {
            Resize(grid.mObserved,s.Armies());
            Resize(grid.mAssigned,s.Armies());
            Resize(grid.mDecay,s.Armies());
            if (preset) for (U k=0;k<s.Armies();++k) s.Preset(At(grid,k));
        }
    }
    void Fields(CInfluenceMap& m,const Scenario& s,bool reading) {
        Require(m.mArmy==(s.HasOwner() ? &army:nullptr) && m.mCount==int(s.Count()) &&
                m.mWidth==int(s.Width()) && m.mHeight==int(s.Height()) && m.mCellSize==int(s.CellSize()));
        Require(m.mCells.size()==s.Count());
        U total=0;
        for (U i=0;i<s.Count();++i) {
            auto& grid=m.mCells[i];
            if (reading) Require(grid.mEntries.size()==s.Contacts(i));
            for (U k=0;k<s.Contacts(i);++k) {
                U id=s.Id(i,k);
                if (!s.GridOnly()) {
                    if (reading) Require(m.mLocations.at(id)==int(i));
                    else m.mLocations[id]=int(i);
                    ++total;
                }
                auto c=s.Get(id);
                InfluenceMapEntry expected{{id},c.owner ? &army:nullptr,
                    {c.position.x,c.position.y,c.position.z},c.blueprint ? &unit:nullptr,
                    ELayer(c.layer),c.identified,c.scale,int(c.ticks)};
                if (reading) {
                    auto& v=grid.mEntries.at(id);
                    Require(v.mId.value==id && v.mArmy==expected.mArmy && v.mBlueprint==expected.mBlueprint);
                    Require(Bits(v.mPosition.x)==Bits(c.position.x) && Bits(v.mPosition.y)==Bits(c.position.y) &&
                            Bits(v.mPosition.z)==Bits(c.position.z));
                    Require(v.mLayer==expected.mLayer && v.mIdentified==c.identified &&
                            v.mScale==c.scale && v.mTicks==int(c.ticks));
                } else grid.mEntries[id]=expected;
            }
            for (U k=0;k<s.Armies();++k) s.Fill(At(grid,k),i,k,reading);
            if (reading) {
                bptest::Lexical(types[7],&grid.mEntries);
                bptest::Lexical(types[8],&grid.mObserved);
                bptest::Lexical(types[9],&grid.mDecay);
            }
        }
        Require(m.mLocations.size()==total);
        if (reading) {
            bptest::Lexical(types[5],&m.mLocations);
            bptest::Lexical(types[6],&m.mCells);
        }
    }
    template<class A> static void Extras(A& a,CInfluenceMap& m,const Scenario& s) {
        if (!s.GridOnly() || s.Legacy()) return;
        auto field=[&](auto& v) {
            auto* type=RTYPE_Of<std::remove_reference_t<decltype(v)>>();
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.Read(type,&v,nullptr);
            else a.Write(type,&v,nullptr);
        };
        auto& grid=m.mCells.front();
        field(grid);
        if (s.Contacts(0)) field(grid.mEntries.at(s.Id(0,0)));
        if (s.Armies()) {
            field(grid.mObserved.front());
            field(grid.mDecay.front());
        }
    }
    void Write(FILE* file,const Scenario& s) {
        CInfluenceMap m;
        Init(m,s);
        Fields(m,s,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
        a.PreRegisterOwned(REF_MakeDynamic(&unit));
        RRef owner{};
        if (s.GridOnly()) types[4]->mSerSave(&a,&m.mCells.front(),!s.Legacy(),nullptr);
        else if (s.Mode()==2) types[0]->mSerSave(&a,&m,0,nullptr);
        else if (s.Mode()) a.Write(types[0],&m,nullptr);
        else a.WritePointer(REF_MakeDynamic(&m),kTrackOwned,&owner);
        Extras(a,m,s);
    }
    void Read(FILE* file,const Scenario& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(REF_MakeDynamic<SimArmy>(&army));
        a.PreRegister(REF_MakeDynamic(&unit));
        CInfluenceMap local;
        CInfluenceMap* m=&local;
        if (s.GridOnly()) {
            Init(local,s,true);
            types[4]->mSerLoad(&a,&m->mCells.front(),!s.Legacy(),nullptr);
        } else if (s.Mode()==2) {
            SerConstructResult out;
            types[0]->mSerLoadConstruct(&a,0,nullptr,&out);
            Require(out.mType==types[0] && out.mState==kTrackUnowned && out.mLoadFields);
            m=static_cast<CInfluenceMap*>(out.mObj);
            types[0]->mSerLoad(&a,m,0,nullptr);
        } else if (s.Mode()) a.Read(types[0],m,nullptr);
        else {
            RRef owner{};
            auto* result=a.ReadPointer(&owner);
            Require(result && result->mType==types[0] && result->mState==kTrackUnowned);
            result->mState=kTrackOwned;
            m=static_cast<CInfluenceMap*>(result->mObj);
        }
        Extras(a,*m,s);
        Fields(*m,s,true);
        if (m!=&local) RRef{m,types[0]}.Delete();
    }
};
} // namespace influencearchive

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return influencearchive::Cases<influencearchive::Native>(
        argc>1 ? std::atoi(argv[1]):256,"influencearchive64.tmp");
}
