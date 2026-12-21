#include "../src/moho/WeaponVector.h"
#include "../src/moho/GameRules.h"
#include "weaponvec_fixture.h"

namespace weaponvec {
using namespace Moho;

struct Rules : RRuleGameRules {
    int ordinal=0;
    RWeaponBlueprint items[4]{{Id(1),this},{Id(2),this},{Id(3),this},{Id(4),this}};
    int NextBlueprintOrdinal() override { return ++ordinal; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RWeaponBlueprint* Get(U i) { return i ? &items[i-1] : nullptr; }
    RWeaponBlueprint* FindWeapon(const RResId& id) override { return Get(LookupId(id.mName)); }
};

struct Driver {
    using Vector=std::vector<RWeaponBlueprint*>;
    Rules rules;
    Vector data;
    gpg::RType* type=gpg::RTYPE_Of<Vector>();
    gpg::RType* ptr=gpg::RTYPE_Of<RWeaponBlueprint*>();
    gpg::RType* item=gpg::RTYPE_Of<RWeaponBlueprint>();
    const gpg::RIndexed* index=type->IsIndexed();
    const gpg::RIndexed* pointer=ptr->IsPointer();
    gpg::RRef owner{&data,type},root{&rules,gpg::RTYPE_Of<RRuleGameRules>()};

    Driver() {
        gpg::RTYPE_Register(&typeid(Rules),root.mType,".?AVRRuleGameRules@Moho@@");
        Check(type->mSize==sizeof(Vector) && index && !type->IsPointer() && type->mSerLoad && type->mSerSave);
        Check(ptr->mSize==sizeof(RWeaponBlueprint*) && ptr->mUnk60 && pointer && pointer==ptr->IsIndexed());
        Check(!ptr->mSerLoad && !ptr->mSerSave && !ptr->mFuncs[5]);
        for (auto* t:{ptr,type}) {
            Check(gpg::RTYPE_FindNamed(t->GetName())==t);
            std::printf("%s %d\n",t->GetName(),t->mVersion);
        }
        for (U k=0;k<=4;++k) CheckSlot(k);
    }
    void CheckSlot(U k) {
        auto* p=rules.Get(k);
        auto ref=gpg::RPointerType<RWeaponBlueprint>::MakeRef(&p);
        Check(gpg::RPointerType<RWeaponBlueprint>::FromRef(ref)==&p);
        PointerText(ptr->GetLexical(ref),p);
        Check(pointer->GetCount(&p)==int(!!k));
        int offset=k==1 ? 3 : 0;
        auto obj=pointer->SubscriptIndex(&p,offset);
        Check(obj.mType==item && obj.mObj==rules.Get(k+offset));
        gpg::TrackedPointerInfo source;
        source.mObj=p;
        source.mType=item;
        auto* slot=rules.Get(1);
        pointer->AssignPointer(&slot,&source);
        Check(slot==p);
        source.mObj=root.mObj;
        source.mType=root.mType;
        pointer->AssignPointer(&slot,&source);
        Check(!slot);

        auto fresh=ptr->NewRef();
        Check(fresh.mType==ptr && fresh.mObj);
        fresh.Delete();
        gpg::RRef out{};
        auto copyNew=reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,gpg::RRef*)>(ptr->mFuncs[1]);
        auto place=reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*)>(ptr->mFuncs[3]);
        auto copyPlace=reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*,gpg::RRef*)>(ptr->mFuncs[4]);
        Check(copyNew(&out,&ref)==&out && out.mType==ptr && *static_cast<RWeaponBlueprint**>(out.mObj)==p);
        out.Delete();
        slot=rules.Get(2);
        Check(place(&out,&slot)==&out && out.mObj==&slot && out.mType==ptr && slot==rules.Get(2));
        Check(copyPlace(&out,&slot,&ref)==&out && out.mObj==&slot && out.mType==ptr && slot==p);
        Check(copyPlace(&out,nullptr,&ref)==&out && !out.mObj && out.mType==ptr);
    }
    void Resize(U n) {
        auto old=data.size();
        index->SetCount(&data,n);
        Check(index->GetCount(&data)==int(n));
        for (auto i=old;i<n;++i) Check(!data[i]);
    }
    void Reserve(U n) { data.reserve(n); }
    void Set(U i,U id) { data[i]=rules.Get(id); }
    void Expect(U i,U id) { Check(data.at(i)==rules.Get(id)); }
    void Insert(U i,U id) { data.insert(data.begin()+i,rules.Get(id)); }
    void Erase(U i) { data.erase(data.begin()+i); }
    void Append(U id) { data.push_back(rules.Get(id)); }

    void Verify(Vector& v,bool loaded) {
        Check(index->GetCount(&v)==int(Count()));
        for (U i=0;i<Count();++i) {
            auto ref=index->SubscriptIndex(&v,i);
            Check(ref.mObj==&v[i] && ref.mType==ptr && v[i]==rules.Get(Expected(i,loaded)));
        }
    }
    void Save(FILE* file,U n) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        out.PreRegisterOwned(root);
        Vector previous;
        for (trial=0;trial<n;++trial) {
            Fill(*this);
            Vector copy(data);
            Verify(copy,false);
            previous=copy;
            Verify(previous,false);
            if (trial%2) data.swap(copy);
            Verify(data,false);
            Lexical(type->GetName(),type->GetLexical(owner),&data);
            out.Write(type,&data,&owner);
            auto* extra=rules.Get(Source(Count()));
            Check(&WriteWeaponPointer(out,extra,&owner)==&out);
            if (!trial) out.WritePointer(root,gpg::kTrackUnowned,&owner);
        }
    }
    void Load(FILE* file,U n) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        in.PreRegister(root);
        for (trial=0;trial<n;++trial) {
            in.Read(type,&data,&owner);
            Verify(data,true);
            auto* extra=rules.Get(4);
            Check(&ReadWeaponPointer(in,extra,&owner)==&in && extra==rules.Get(Expected(Count(),true)));
            if (!trial) {
                extra=rules.Get(1);
                ReadWeaponPointer(in,extra,&owner);
                Check(!extra);
            }
        }
    }
};
} // namespace weaponvec

int main(int argc,char** argv) {
    Moho::WEAPON_RegisterPointerVector();
    gpg::SER_RunHelpers();
    abilityvec::Cases<weaponvec::Driver,1>(argc>1 ? std::atoi(argv[1]) : 256,"weaponvec64.tmp",0);
    return Moho::RBlueprint::InstanceCount() ? 1 : 0;
}
