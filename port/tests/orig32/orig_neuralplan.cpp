#include "child_plan.h"
#include "strategy_manager.h"
#include "../neuralplan_fixture.h"

namespace commandplan {
struct Session {
    inline static U manager;
    static void Start() {
        condition32::RegisterTasks();
        strategy32::strategy::Register();
        manager=strategy32::strategy::New();
    }
    static void Finish() {
        strategy32::strategy::Drop(manager);
        strategy32::strategy::Finish();
        condition32::FinishTasks();
    }
    template<class A> static void Bind(A& a,bool read) {
        cmdlist32::Bind(a,read,manager,Lookup(0x153faf0));
        U owner[2]{},alias=0;
        if (read) Require(Call(0x8ec060,{P(owner),0,0,0,P(&a),P(&alias)})==P(&a) && alias==manager);
        else Require(Call(0x8ec0c0,{P(owner),manager},{P(&a)})==P(&a));
        alias=0;
        if (read) Require(Call(0x8eb810,{P(owner),P(&a),0,0,0,P(&alias)})==P(&a) && alias==manager);
        else Require(Call(0x8ec0c0,{P(owner),manager},{P(&a)})==P(&a));
    }
};
struct Neural {
    inline static constexpr Descriptor descriptions[]{
        {0x1562334,0x1a8,0x13868a0,0,0,0x8e99b0,0x8e5450,0x8e9fb0,0x8ea160,
         0x8e9910,0x8e9760,0x8e9590,false,true},
        {0x1562428,0x190,0x138711c,0,0,0x8f2d40,0x8ed9c0,0x8f2e50,0x8f3170,
         0x8f2ca0,0x8f2c60,0x8f2bc0,false,true},
        {0x1562518,0x180,0x13877bc,0,0,0x8fa880,0x8f64b0,0x8fa970,0x8faa20,
         0x8fa7e0,0x8fa7c0,0x8fa740,false,true}
    };
    static void Register() {
        squad32::CheckHelper(0x18e7cbc,0x8e5450,0x8e5470,0x8e5490,0x8e95b0,0x8e54c0,0x8e54f0);
        squad32::CheckHelper(0x18e7e64,0x8ed9c0,0x8ed9e0,0x8eda00,0x8f2be0,0x8eda30,0x8eda60);
        squad32::CheckHelper(0x18e7f6c,0x8f64b0,0x8f64d0,0x8f64f0,0x8fa760,0x8f6520,0x8f6550);
        for (U f:{0x1082cf0,0x1082d10,0x1082fe0,0x1083000,0x1083250,0x1083270,0xb661b0}) Call(f);
        for (U desc:{0x1535450,0x155bdd0,0x153a134,0x1534628,0x1539198,0x1546cf8}) Require(Lookup(desc));
    }
    static void Finish() {
        for (U f:{0x10b5a20,0x10b59c0,0x10b57b0,0x10b5750,0x10b54d0,0x10b5470}) Call(f);
    }
    template<class SlotFn,class Link>
    static void Fields(U p,Case data,bool read,SlotFn slot,Link link) {
        NeuralCase d{data};
        auto scalar=[&](U offset,float f) {
            U bits;
            std::memcpy(&bits,&f,4);
            slot(offset,bits);
        };
        auto point=[&](U offset,U n) {
            scalar(offset,d.Number(n));
            scalar(offset+4,-d.Number(n+1));
            scalar(offset+8,d.Number(n+2));
        };
        auto byte=[&](U offset,bool flag) {
            auto& field=*reinterpret_cast<unsigned char*>(p+offset);
            if (read) Require(field==flag);
            else field=flag;
        };
        auto vector=[&](U offset,U desc,U size,U count) {
            U type=Lookup(desc);
            U idx=Call(Slot(type,6),{0,type});
            if (!read) Call(Slot(idx,2),{0,idx},{p+offset,count});
            U begin=Word(p+offset+4);
            Require(Word(p+offset+8)==begin+size*count);
            return begin;
        };
        auto category=[&](U offset,U n) {
            U object=p+offset,ptr=Word(object+16),mask=1u<<d.Bit(n);
            if (read) Require(!Word(object+8) && Word(object+20)==ptr+4 && Word(ptr)==mask);
            else {
                Word(object+20)=ptr+4;
                Word(ptr)=mask;
            }
        };
        auto text=[&](U object,const std::string& value) {
            if (read) Require(squad32::Text(object)==value);
            else squad32::Text(object,value);
        };
        bool air=d.Air(),land=d.Land();
        U delta=land ? 4:0;
        slot(0x40,d.Flag(3)?Session::manager:0);
        point(0x44,0);
        point(0x50,3);
        point(0x5c,6);
        point(0x68,9);
        auto names=d.Strings();
        U strings=vector(0x74+delta,0x1535450,28,names.size());
        for (U i=0;i<names.size();++i) text(strings+28*i,names[i]);
        U route=vector(0x84+delta,0x155bdd0,12,d.Points());
        for (U i=0;i<d.Points();++i) point(route-p+12*i,12+3*i);
        byte(0x94+delta,d.Flag(0));
        byte(0x95+delta,d.Flag(1));
        scalar(0x98+delta,d.Number(1));
        scalar(0x9c+delta,d.Number(2));
        link(0xa0+delta,1);
        scalar(0xa8+delta,d.Number(3));
        scalar(0xac+delta,d.Number(4));
        scalar(0xb0+2*delta,d.Number(5));
        scalar(0xb4+2*delta,d.Number(6));
        slot(0xbc+2*delta,d.i*3);
        slot(0xc0+2*delta,d.i%16-1);
        for (U n=0;n<4;++n) {
            auto samples=d.Samples(n);
            U values=vector((air?0xe4:land?0xd4:0xc8)+16*n,0x153a134,4,samples.size());
            for (U i=0;i<samples.size();++i) scalar(values-p+4*i,samples[i]);
        }
        category(air?0x158:land?0x140:0x130,0);
        if (air && (!read || d.Present(0))) {
            text(p+0xc4,d.Id(2));
            slot(0xe0,d.Layer());
        }
        if (land) {
            byte(0x9b,d.Flag(5));
            scalar(0xb4,d.Number(7));
            if (!read || d.Present(0)) byte(0x74,d.Flag(6));
        }
        byte(0x96+delta,(!read || d.Present(0)) && d.Flag(4));
        U set=p+(air?0x128:land?0x118:0x108),begin=Word(set+8),weak=Word(p+0xa0+delta);
        if (!read && weak) {
            Word(begin)=weak+4;
            Word(set+12)=begin+4;
        }
        if (read) {
            if (weak && d.Present(1)) Require(Word(set+12)==begin+4 && Word(begin)==weak+4);
            else Require(Word(set+12)==begin);
        }
        if (!read || d.Present(2)) category(air?0x180:land?0x168:0x158,1);
        scalar(0xb8+2*delta,read && !d.Present(3) ? 1.f:d.Number(8));
        slot(air?0x150:land?0xd0:0xc4,read && !d.Present(3) ? 0:0x81000000u+d.i);
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::Neural,commandplan::Session>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):512,"neuralplan32.tmp");
}
