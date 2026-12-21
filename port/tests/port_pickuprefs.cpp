#include "abilitylists_fixture.h"
#include "../src/moho/CommandCargoReflect.h"
#include "../src/moho/CommandLoadUnits.h"
#include "../src/moho/Unit.h"
#include "gpg/Archive.h"

namespace pickuprefs {
using namespace abilitylists;
using namespace Moho;
using namespace gpg;
using Candidate=CUnitLoadUnits::Candidate;
using List=std::vector<Candidate>;

struct Native {
    WeakLink* heads[4]{};
    Candidate value;
    static void Setup() {
        COMMAND_RegisterCargoTasks();
        SER_RunHelpers();
        auto* type=RTYPE_Of<List>();
        List v(1);
        v[0].distanceSquared=71;
        auto verify=[&](auto operation) {
            bool caught=false;
            try { operation(); }
            catch (const std::length_error& e) { caught=std::string(e.what())=="vector<T> too long"; }
            Check(caught && v.size()==1 && v[0].distanceSquared==71);
        };
        verify([&] { type->IsIndexed()->SetCount(&v,0x15555556u); });
        const char* path="pickuprefs64.tmp";
        {
            auto fp=std::shared_ptr<FILE>(std::fopen(path,"w+b"),std::fclose);
            Check(fp.get());
            { BinaryWriteArchive a(fp);a.WriteUInt(0x15555556u); }
            std::rewind(fp.get());
            BinaryReadArchive reader(fp);
            verify([&] { type->mSerLoad(&reader,&v,0,nullptr); });
        }
        Check(!std::remove(path));
    }
    void Init(Candidate& c,const Sample& d,U i) {
        U k=d.Owner(i);
        c.unit.WeakLink::Set(k<4?heads+k:nullptr);
        c.distanceSquared=float(d.id*103+i);
    }
    void Dump(const List& a,const List& b={}) const {
        for (auto* x:{&a,&b}) {
            std::printf(" %zu:",x->size());
            for (const auto& c:*x) std::printf("%u,",U(c.distanceSquared));
        }
        for (auto& head:heads) {
            std::putchar('/');
            U n=0;
            for (auto* p=head;p;p=p->mNext) {
                Check(++n<=a.size()+b.size()+1 && p->mOwner==&head);
                U i=0;
                while (i<a.size()+b.size() && p!=(i<a.size()?&a[i].unit:&b[i-a.size()].unit)) ++i;
                if (p==&value.unit) i=63;
                Check(i==63 || i<a.size()+b.size());
                Member(i);
            }
        }
    }
    void Exercise(const Sample& d) {
        List a;
        a.reserve(d.capacity);
        a.resize(d.size);
        for (U j=0;j<d.size;++j) Init(a[j],d,j);
        Init(value,d,13);
        auto& fill=d.index==~0u?value:a[d.index];
        auto ref=REF_Make(&fill);
        Check(ref.mObj==&fill && ref.mType==RTYPE_Of<Candidate>());
        InsertWeakRecords<0x15555555u>(a,d.at,d.n,fill);
        Check(a.size()==d.size+d.n);
        Dump(a);
        struct Interrupt {};
        try {
            List b(a);
            Dump(a,b);
            throw Interrupt{};
        } catch (const Interrupt&) { Dump(a); }
        List b;
        b.reserve(d.room);
        b.resize(d.other);
        for (U j=0;j<d.other;++j) Init(b[j],d,j+18);
        const auto* src=&a;
        a=*src;b=a;
        Dump(a,b);
        for (int j=0;j<2;++j) {
            a.swap(a);a.swap(b);
            Dump(a,b);
        }
        a.reserve(d.room);
        Dump(a,b);
        RTYPE_Of<List>()->IsIndexed()->SetCount(&a,d.id%19);
        Dump(a,b);
        a.clear();b.clear();
        value.unit.Set(nullptr);
        for (auto* head:heads) Check(!head);
    }
    static void Finish() {}
};
} // namespace pickuprefs
int main(int argc,char** argv) { return abilitylists::Run<pickuprefs::Native>(argc,argv); }
