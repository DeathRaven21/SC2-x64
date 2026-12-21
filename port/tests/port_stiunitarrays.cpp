#include "sti_unit_arrays.h"

namespace unitarrays {
using namespace unit64;

// Native lifetime and alignment checks supplement the game records. Only
// live slots may keep resources alive, including through reset and spill.
struct alignas(64) Tracked {
    static inline int alive=0;
    std::shared_ptr<int> token;
    Tracked() { ++alive; }
    Tracked(const Tracked& t):token(t.token) { ++alive; }
    Tracked& operator=(const Tracked&)=default;
    ~Tracked() { --alive; }
};
static void Lifetime() {
    using V=gpg::managed_fastvector_n<Tracked,1>;
    V a;
    Check(!Tracked::alive);
    for (U pass=0;pass<8;++pass) {
        Check(a.IsInline() && a.empty() && a.capacity()==1);
        a.resize(1);
        Check(Tracked::alive==1 && std::uintptr_t(a.data())%64==0);
        a[0].token=std::make_shared<int>(pass);
        std::weak_ptr<int> token=a[0].token;
        a.resize(7,a[0]);
        Check(a.size()==7 && a.capacity()==7 && !a.IsInline() && token.use_count()==7);
        Check(Tracked::alive==7 && std::uintptr_t(a.data())%64==0);
        a.EraseRange(a.begin()+1,a.end()-1);
        Check(Tracked::alive==2 && token.use_count()==2);
        a.InsertRange(a.begin()+1,a.begin(),a.end());
        Check(Tracked::alive==4 && token.use_count()==4 && a.capacity()==7);
        a.InsertRange(a.begin(),a.begin(),a.end());
        Check(Tracked::alive==8 && token.use_count()==8 && a.capacity()==14);
        {
            V b(a),c;
            c=b;
            Check(b.capacity()==8 && c.capacity()==8 && b.data()!=a.data());
            a.clear();
            b.resize(1);
            Check(Tracked::alive==9 && token.use_count()==9);
            b.ResetStorage();
            Check(token.use_count()==8 && b.IsInline());
        }
        Check(!Tracked::alive && token.expired());
        a.ResetStorage();
    }
}

struct Native : ArraySetup {
    Native() {
        Storage from,dst;
        auto a=from.View(),b=dst.View();
        Set(a,1);
        Resize(b,1);
        Check(!b.weapons[0].mLayer && b.weapons[0].mUnknown124==10000);
        Check(b.abilities[0].mActivationTick==-1 && !b.abilities[0].mCommandTask);
        Check(b.upgrades[0].mUnknown00 && b.upgrades[0].mName.empty());
        auto insert=[](auto& out,auto& in) {
            out.InsertRange(out.begin(),in.begin(),in.begin()+1);
            out.reserve(12);
            out.InsertRange(out.begin(),in.begin()+1,in.begin()+2);
            out.InsertRange(out.end()-1,in.begin()+2,in.begin()+4);
            out.EraseRange(out.begin()+1,out.begin()+2);
        };
        insert(b.weapons,a.weapons);
        insert(b.abilities,a.abilities);
        insert(b.upgrades,a.upgrades);
        for (U k=0;k<3;++k) {
            Verify(b.weapons[k],Ordinal(1,k+1));
            Verify(b.abilities[k],Ordinal(1,k+1));
            Verify(b.upgrades[k],Ordinal(1,k+1));
        }
    }
    void Save(FILE* f,U n) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Storage source,dest;
        auto v=source.View();
        for (U i=0;i<n;++i) {
            if (i%5==1) v.Reset();
            Set(v,i);
            Storage copy(source);
            dest=copy;
            VerifyArrays(copy.View(),i);
            VerifyArrays(dest.View(),i);
            for (U j=0;j<3;++j) {
                auto t=vectors[j];
                if (i%4==1) t->mSerSave(&a,v.Address(j),1,nullptr);
                else a.Write(t,v.Address(j),nullptr);
            }
        }
    }
    void Load(FILE* f,U n) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Storage target;
        auto v=target.View();
        for (U i=0;i<n;++i) {
            if (i%5==1) v.Reset();
            for (U j=0;j<3;++j) {
                auto t=vectors[j];
                if (i%4==1) t->mSerLoad(&a,v.Address(j),1,nullptr);
                else a.Read(t,v.Address(j),nullptr);
            }
            VerifyArrays(v,i);
        }
    }
};
} // namespace unitarrays

int main(int argc,char** argv) {
    unitarrays::Lifetime();
    return anires::Run<unitarrays::Native>(argc>1 ? std::atoi(argv[1]) : 256,"stiunitarrays64.tmp");
}
