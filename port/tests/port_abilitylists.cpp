#include "abilitylists_fixture.h"
#include "../src/moho/AbilityEffects.h"
#include "../src/moho/AbilityEnableState.h"
#include "../src/moho/AbilityWeapons.h"
#include <algorithm>
#include <type_traits>

namespace abilitylists {
using namespace Moho;
using Link=ScopedWeakPtr<IEffect>;

struct Native {
    WeakLink* heads[4]{};
    Link value;

    static void Setup() {
        AbilityEffects empty;
        bool caught=false;
        try { InsertWeak(empty,0,0x20000000u,Link{}); }
        catch (const std::length_error& e) { caught=std::string(e.what())=="vector<T> too long"; }
        Check(caught && empty.empty());
    }
    template<class T> void Init(T& x,const Sample& d,U i) {
        if constexpr (std::is_same_v<T,Link>) {
            U k=d.Owner(i);
            x.WeakLink::Set(k<4?heads+k:nullptr);
        } else x={Name(d.id,i),Enabled(d.id,i)};
    }
    template<class T> void Dump(const std::vector<T>& a,const std::vector<T>& b={}) const {
        for (auto& x:{&a,&b}) {
            std::printf(" %zu:",x->size());
            if constexpr (std::is_same_v<T,AbilityEnableState>) {
                for (auto& it:*x) Label(it.mAbilityId,it.mEnabled);
            } else if constexpr (std::is_same_v<T,AbilityTaskWeaponState>) {
                for (auto& it:*x) Label(it.mLabel,it.mEnabled);
            }
        }
        if constexpr (std::is_same_v<T,Link>) {
            for (auto& head:heads) {
                std::putchar('/');
                U n=0;
                for (auto* p=head;p;p=p->mNext) {
                    Check(++n<=a.size()+b.size()+1 && p->mOwner==&head);
                    U i=0;
                    while (i<a.size()+b.size() && p!=(i<a.size()?&a[i]:&b[i-a.size()])) ++i;
                    if (p==&value) i=63;
                    Check(i==63 || i<a.size()+b.size());
                    Member(i);
                }
            }
        }
    }
    template<class T> void ExerciseType(const Sample& d,T& item) {
        using V=std::vector<T>;
        V a;
        a.reserve(d.capacity);
        a.resize(d.size);
        for (U j=0;j<d.size;++j) Init(a[j],d,j);
        Init(item,d,13);
        auto& fill=d.index==~0u?item:a[d.index];
        if constexpr (std::is_same_v<T,Link>) InsertWeak(a,d.at,d.n,fill);
        else a.insert(a.begin()+d.at,d.n,fill);
        Check(a.size()==d.size+d.n);
        Dump(a);
        struct Interrupt {};
        try {
            V b(a);
            Dump(a,b);
            throw Interrupt{};
        } catch (const Interrupt&) { Dump(a); }
        V b;
        b.reserve(d.room);
        b.resize(d.other);
        for (U j=0;j<d.other;++j) Init(b[j],d,j+18);
        const auto* src=&a;
        a=*src;
        b=a;
        Dump(a,b);
        a.swap(b);
        if constexpr (std::is_same_v<T,AbilityTaskWeaponState>)
            if (b.size()>1) std::copy_backward(b.begin(),b.end()-1,b.end());
        Dump(a,b);
    }
    void Exercise(const Sample& d) {
        AbilityEnableState enable;
        AbilityTaskWeaponState weapon;
        ExerciseType(d,value);
        value.Set(nullptr);
        for (auto* head:heads) Check(!head);
        ExerciseType(d,enable);
        ExerciseType(d,weapon);
    }
    static void Finish() {}
};
} // namespace abilitylists

int main(int argc,char** argv) { return abilitylists::Run<abilitylists::Native>(argc,argv); }