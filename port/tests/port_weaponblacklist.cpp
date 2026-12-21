#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"
#include "blueprint_types.h"
#include "weaponblacklist_fixture.h"

namespace wbtest {
using namespace Moho;
using namespace gpg;
struct Native {
    UnitWeapon weapon;
    std::vector<SBlackListInfo>& v=weapon.mBlackList;
    Entity plain[slots-1];
    Unit unit;
    RType *item,*list;
    const RIndexed* idx;
    Native() {
        Unit::RegisterReflection();
        BLACKLIST_RegisterReflection();
        BLACKLIST_RegisterReflection();
        SER_RunHelpers();
        item=bptest::Describe<SBlackListInfo>();
        list=bptest::Describe<std::vector<SBlackListInfo>>();
        idx=list->IsIndexed();
        Check(idx && item->mSerLoad && item->mSerSave);
        bool caught=false;
        try { InsertWeakRecords<0x15555555u>(v,0,0x15555556u,{}); }
        catch (const std::length_error&) { caught=true; }
        Check(caught && v.empty());
        caught=false;
        try { weapon.ReserveBlacklist(0x15555556u); }
        catch (const std::length_error&) { caught=true; }
        Check(caught && v.empty());
    }
    Entity* Target(U n) {
        if (n==slots) return nullptr;
        return n<slots-1?plain+n:static_cast<Entity*>(&unit);
    }
    void Move(U n,U bits) {
        auto& p=Target(n)->mVariable.mTransform44.position.x;
        std::memcpy(&p,&bits,4);
    }
    void Expire(U n) { WEAK_InvalidateAll(Target(n)->mWeakHead); }
    U Count() const { return U(v.size()); }
    void Clear(U) { weapon.ClearBlacklist(); }
    void Reserve(U n) { weapon.ReserveBlacklist(n); }
    void Add(U n) { weapon.BlacklistTarget(Target(n)); }
    void Tick() { weapon.UpdateBlacklist(); }
    void Resize(U n) { idx->SetCount(&v,n); }
    void Insert(U at,U n,U src) { InsertWeakRecords<0x15555555u>(v,at,n,v[src]); }
    void Erase(U n) { Check(v.erase(v.begin()+n)==v.begin()+n); }
    void Copies(U k) {
        std::vector<SBlackListInfo> temp(v);
        auto trace=[&] {
            Emit(U(temp.capacity()));
            Emit(U(temp.size()));
            for (const auto& entry:temp) Emit(entry.mTicks);
            for (U i=0;i<slots;++i) {
                std::putchar('/');
                for (auto* p=Target(i)->mWeakHead;p;p=p->mNext) {
                    U j=0;
                    while (j<v.size() && p!=&v[j].mEntity) ++j;
                    if (j<v.size()) Emit(j);
                    else {
                        j=0;
                        while (j<temp.size() && p!=&temp[j].mEntity) ++j;
                        Check(j<temp.size());Emit(100+j);
                    }
                }
            }
        };
        trace();
        if (Count()) {
            U n=Count()/2;
            temp.resize(n);
            temp=v;
            trace();
            const auto& alias=temp;
            temp=alias;
            std::vector<SBlackListInfo>{}.swap(temp);
            Check(!temp.capacity());
            temp=v;
            trace();
            for (auto& entry:v) {
                auto ref=REF_MakeDynamic(&entry);
                Check(ref.mObj==&entry && ref.mType==item);
            }
            temp.resize(k%Count());
        }
        temp.swap(temp);
        temp.swap(v);trace();
        v.swap(temp);trace();
        std::vector<SBlackListInfo>{}.swap(temp);
        Check(!temp.capacity());
    }
    void Trace() {
        Check(idx->GetCount(&v)==int(v.size()));
        bptest::Lexical(list,&v);
        Emit(U(v.capacity()));
        for (U i=0;i<=slots;++i) Emit(weapon.IsBlacklisted(Target(i)));
        for (U i=0;i<v.size();++i) {
            auto r=idx->SubscriptIndex(&v,i);
            Check(r.mObj==&v[i] && r.mType==item);
            U j=0;
            while (j<=slots && Target(j)!=v[i].mEntity.Get()) ++j;
            Check(j<=slots);Emit(j);Emit(v[i].mTicks);
        }
        for (U i=0;i<slots;++i) {
            std::putchar('/');
            for (auto* p=Target(i)->mWeakHead;p;p=p->mNext) {
                U j=0;
                while (j<v.size() && p!=&v[j].mEntity) ++j;
                Check(j<v.size());Emit(j);
            }
        }
    }
    void Encode(FILE* f,U k) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<slots;++i) a.PreRegisterOwned(REF_MakeDynamic(Target(i)));
        a.Write(list,&v,nullptr);
        if (k%2) item->mSerSave(&a,&v.front(),0,nullptr);
        else a.Write(item,&v.front(),nullptr);
    }
    void Decode(FILE* f,U k) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<slots;++i) a.PreRegister(REF_MakeDynamic(Target(i)));
        a.Read(list,&v,nullptr);
        SBlackListInfo copy;
        if (k%2) item->mSerLoad(&a,&copy,0,nullptr);
        else a.Read(item,&copy,nullptr);
        Check(copy.mEntity.Get()==v.front().mEntity.Get() && copy.mTicks==v.front().mTicks);
    }
};
} // namespace wbtest
int main(int argc,char** argv) {
    return actorser::Cases<wbtest::Cases<wbtest::Native>>(argc,argv,"weaponblacklist64.tmp");
}
