#pragma once
#include "../abilityvec_fixture.h"
#include "bvser.h"
#include "ref_view.h"
#include <type_traits>

namespace abilityvec {
using bvser32::Lookup;
using bvser32::Slot;
using bvser32::Word;
struct Vector { U proxy=0,begin=0,end=0,cap=0; };
static_assert(sizeof(Vector)==16);

template<class O,class=void> struct HasAssignment : std::false_type {};
template<class O> struct HasAssignment<O,std::void_t<decltype(&O::Assign)>> : std::true_type {};

template<class O,class=void> struct HasSaveExtra : std::false_type {};
template<class O> struct HasSaveExtra<O,std::void_t<decltype(&O::SaveExtra)>> : std::true_type {};

template<class O,class=void> struct HasLoadExtra : std::false_type {};
template<class O> struct HasLoadExtra<O,std::void_t<decltype(&O::LoadExtra)>> : std::true_type {};

template<class O,class=void> struct HasBegin : std::false_type {};
template<class O> struct HasBegin<O,std::void_t<decltype(&O::Begin)>> : std::true_type {};

template<class O,class=void> struct HasEnd : std::false_type {};
template<class O> struct HasEnd<O,std::void_t<decltype(&O::End)>> : std::true_type {};

template<class O,class=void> struct HasResize : std::false_type {};
template<class O> struct HasResize<O,std::void_t<decltype(&O::Resize)>> : std::true_type {};

// Partner to tests/blueprint_vector.h. Ops provides addresses and calls
// specific to an element type. Keep all RTypes registered until the last
// archive closes as the name lookup can still visit earlier vector types.
template<class Ops> struct Driver {
    Vector data;
    U t=Ops::Type(),element=Ops::Element();
    U index=Call(Slot(t,6),{0,t});
    U stride=Word(element+8);
    static inline U owner[2]{};

    static void __cdecl SaveItem(U a,U obj,int version,U context) {
        Check(!version && context==P(owner));
        U code=Code(ordinal++);
        Ops::Sample(obj,code,false);
        Call(Slot(a,8),{0,a},{code});
    }
    static void __cdecl LoadItem(U a,U obj,int version,U context) {
        Check(!version && context && !Word(context) && !Word(context+4));
        U code=0;
        Call(Slot(a,9),{0,a},{P(&code)});
        Check(code==Code(ordinal++));
        Ops::Sample(obj,code,true);
    }
    const char* Name() const { return reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})); }
    Driver() {
        Check(Word(t+8)==16 && index==t+0x64 && Word(t+20) && Word(t+28));
        Check(stride && !Word(element+20) && !Word(element+28) && !Call(Slot(t,7),{0,t}));
        Check(Call(0xb5c9c0,{},{P(Name())})==t);
        std::printf("%s %d\n",Name(),Word(t+12));
        if constexpr (HasBegin<Ops>::value) Ops::Begin(data);
        owner[0]=P(&data);
        owner[1]=t;
        Word(element+20)=P(reinterpret_cast<void*>(SaveItem));
        Word(element+28)=P(reinterpret_cast<void*>(LoadItem));
    }
    ~Driver() {
        if constexpr (HasEnd<Ops>::value) Ops::End(data);
        else Ops::Destroy(data);
        Word(element+20)=Word(element+28)=0;
    }
    void Resize(Vector& v,U n) {
        if constexpr (HasResize<Ops>::value) {
            if (trial%2 && &v==&data) Ops::Resize(v,n);
            else Call(Slot(index,2),{0,index},{P(&v),n});
        } else Call(Slot(index,2),{0,index},{P(&v),n});
        Check(Call(Slot(index,1),{0,index},{P(&v)})==n && v.end-v.begin==stride*n);
    }
    void Verify(const Vector& v,bool fill) {
        Check(Call(Slot(index,1),{0,index},{P(&v)})==Count());
        for (U i=0;i<Count();++i) {
            U ref[2]{};
            Check(Call(Slot(index,0),{0,index},{P(ref),P(&v),i})==P(ref));
            Check(ref[0]==v.begin+i*stride && ref[1]==element);
            Ops::Verify(v,i,ref[0]);
            Ops::Sample(ref[0],Code(i),fill);
            if (!i && fill) Ops::Placement(ref[0],Code(i));
        }
    }
    void Save(FILE* file,U n) {
        bvser32::Writer out(file);
        Vector previous;
        for (trial=0;trial<n;++trial) {
            Resize(data,Count());
            Verify(data,true);
            Vector copy;
            Ops::Copy(copy,data);
            Verify(copy,false);
            if constexpr (HasAssignment<Ops>::value) {
                Ops::Assign(previous,copy);
                Verify(previous,false);
            }
            if (trial==1) Ops::Reserve(data,32);
            if (trial%2) Ops::Swap(data,copy);
            Ops::Destroy(copy);
            Verify(data,false);
            reftest::Text text;
            Call(Slot(t,4),{0,t},{P(&text),P(owner)});
            Lexical(Name(),std::string(reftest::Data(text),text.size),&data);
            ordinal=0;
            Call(0xb66df0,{P(&out),0,0,0,t},{P(&data),P(owner)});
            if (Count()) {
                Vector extra;
                Resize(extra,1);
                Ops::Sample(extra.begin,Code(Count()),true);
                if constexpr (HasSaveExtra<Ops>::value) Ops::SaveExtra(P(&out),extra.begin,P(owner));
                else Call(0xb66df0,{P(&out),0,0,0,element},{extra.begin,P(owner)});
                Ops::Destroy(extra);
            }
            Check(ordinal==Count()+!!Count());
        }
        if constexpr (HasAssignment<Ops>::value) Ops::Destroy(previous);
    }
    void Load(FILE* file,U n) {
        bvser32::Reader in(file);
        for (trial=0;trial<n;++trial) {
            ordinal=0;
            Call(0xb66560,{t,0,0,0,P(&in)},{P(&data),P(owner)});
            Verify(data,false);
            if (Count()) {
                Vector extra;
                Resize(extra,1);
                U blank[2]{};
                if constexpr (HasLoadExtra<Ops>::value) Ops::LoadExtra(P(&in),extra.begin,P(blank));
                else Call(0xb66560,{element,0,0,0,P(&in)},{extra.begin,P(blank)});
                Ops::Sample(extra.begin,Code(Count()),false);
                Ops::Destroy(extra);
            }
            Check(ordinal==Count()+!!Count());
        }
    }
};
} // namespace abilityvec
