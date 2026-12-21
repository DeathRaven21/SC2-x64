#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace usercommands {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }

struct Sample {
    U source,beat,formation,number,type,units,offset;
    int add,subtract;
    float point[3];
    U cells[4];
    explicit Sample(U i)
        : source(i%23==22 ? 255:i%255),beat(i%4==1 ? ~0u-i%2:0x7fffffffu-i%3),
          formation(2+i),number(i%13),type(1+i%44),units(i%3),offset(i%3),
          add(int(i%11)-3),subtract(i%5==2 ? -1:int(i%17)),
          point{(i%191)*.25f,7.f,-float(i%95)} {
        for (U j=0;j<4;++j) cells[j]=i+j*0xa0001u;
    }
};
template<class DB> void Run(U i) {
    Sample s(i);
    DB db(s);
    const U id=db.Allocate();
    Show(id);
    if (id==~0u) {
        Check(s.source==255);
        std::putchar('\n');
        return;
    }
    U other=db.Allocate(),remote=id^(1u<<24);
    db.Create(id,true,s.beat,s.formation);
    db.Create(other,true,s.beat+1,s.formation+1);
    db.Create(remote,false,s.beat,s.formation+2);
    db.Bind(id);
    db.Read(id);
    db.Create(id,false,s.beat+1,s.formation+77);
    db.Edit(id);
    db.Read(id);
    db.Advance(s.beat-1);
    db.Read(id);
    db.Advance(s.beat);
    db.Read(id);
    db.Read(other);
    db.Advance(s.beat+1);
    db.Read(id);
    db.Read(other);
    db.Advance(s.beat+2);
    db.Read(id);
    db.Advance(s.beat+3);
    db.Read(id);
    db.Remove(id,remote);
    db.Read(id);
    db.Read(remote);
    db.CheckEmpty();
    Show(db.Allocate());
    for (U j=0;j<99;++j) db.Advance(s.beat+4+j);
    Show(db.Allocate());
    for (U j=0;j<12;++j) db.Create(db.Allocate(),j%2,s.beat+4+j,j+2);
    std::putchar('\n');
}
template<class DB> int Test(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) Run<DB>(i);
    return 0;
}
} // namespace usercommands
