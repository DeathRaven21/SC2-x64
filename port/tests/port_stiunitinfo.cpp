#include "sti_unit_info.h"

namespace unitinfo {
using namespace unit64;

struct Native : Setup {
    Native() {
        Weapon v;
        Check(!v.mLayer && v.mUnknown120==0 && v.mUnknown124==10000 && v.mUnknown128==0);
        U nan=0x7f812345;
        std::memcpy(&v.mUnknown120,&nan,4);
        Weapon copy(v),dst;
        dst=v;
        Check(floats::Bits(copy.mUnknown120)==0x7fc12345 && floats::Bits(dst.mUnknown120)==0x7fc12345);
        struct Override : Ability { bool CanActivate(int tick) const override { return tick==7; } } derived;
        const STIAbilityInfo& view=derived;
        Check(view.CanActivate(7) && !view.CanActivate(6));
        auto t=types[1];
        auto out=t->NewRef();
        auto* p=static_cast<Ability*>(out.mObj);
        Check(out.mType==t && !p->mCommandTask && p->mName.empty() && !p->mEnabled);
        Check(p->mActivationTick==-1 && p->mCooldownTick==-1 && !p->mState);
        reinterpret_cast<void (*)(void*)>(t->mFuncs[2])(p);
        reinterpret_cast<void (*)(void*)>(t->mFuncs[2])(nullptr);
    }
    void Copies(Ability& v,U i) {
        auto t=types[1];
        auto ref=gpg::REF_MakeDynamic(&v);
        gpg::RRef out;
        reinterpret_cast<gpg::RRef* (*)(gpg::RRef*,gpg::RRef*)>(t->mFuncs[1])(&out,&ref);
        Check(out.mType==t && out.mObj!=&v);
        Verify(*static_cast<Ability*>(out.mObj),i);
        reinterpret_cast<void (*)(void*)>(t->mFuncs[2])(out.mObj);
        alignas(Ability) unsigned char place[sizeof(Ability)];
        auto construct=reinterpret_cast<gpg::RRef* (*)(gpg::RRef*,void*,gpg::RRef*)>(t->mFuncs[4]);
        auto destroy=reinterpret_cast<void (*)(void*)>(t->mFuncs[5]);
        construct(&out,place,&ref);
        Check(out.mType==t && out.mObj==place);
        Verify(*static_cast<Ability*>(out.mObj),i);
        destroy(place);
        construct(&out,nullptr,&ref);
        Check(out.mType==t && !out.mObj);
        reinterpret_cast<gpg::RRef* (*)(gpg::RRef*,void*)>(t->mFuncs[3])(&out,place);
        Check(out.mObj==place && !static_cast<Ability*>(out.mObj)->mCommandTask);
        destroy(place);
    }
    void Save(FILE* f,U n) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Weapon w;
        Ability b;
        Upgrade u;
        for (U i=0;i<n;++i) {
            Fill(w,i);
            Fill(b,i);
            Fill(u,i);
            Copies(b,i);
            Weapon copy(w),assigned;
            assigned=copy;
            Verify(assigned,i);
            void* ptr[]{&assigned,&b,&u};
            for (U j=0;j<3;++j) {
                auto t=types[j];
                if (i%6==1 || i%6>=4) t->mSerSave(&a,ptr[j],1,nullptr);
                else a.Write(t,ptr[j],nullptr);
            }
        }
    }
    void Load(FILE* f,U n) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Weapon w;
        Ability b;
        Upgrade u;
        for (U i=0;i<n;++i) {
            void* ptr[]{&w,&b,&u};
            for (U j=0;j<3;++j) {
                auto t=types[j];
                if (i%6==1 || i%6>=4) t->mSerLoad(&a,ptr[j],1,nullptr);
                else a.Read(t,ptr[j],nullptr);
            }
            Verify(w,i);
            Verify(b,i);
            Verify(u,i);
        }
    }
};
} // namespace unitinfo

int main(int argc,char** argv) {
    return anires::Run<unitinfo::Native>(argc>1 ? std::atoi(argv[1]) : 256,"stiunitinfo64.tmp");
}
