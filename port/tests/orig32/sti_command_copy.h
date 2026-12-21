#pragma once
#include "command_vectors.h"
#include "../sticommand_fixture.h"

namespace cmd32 {
struct alignas(8) CommandData {
    Vector entities;
    U type,target[10],pad;
    Vector cells;
    U extra[5];

    void Init(U i) {
        sticmd::Sample s(i);
        Call(0x6031f0,{P(this)});
        type=s.type;
        std::memcpy(target,s.target,sizeof(target));
        std::memcpy(extra,s.extra,16);
        extra[4]=s.tag;
        U data[24];
        for (U k=0;k<24;++k) data[k]=sticmd::Value(i,k);
        U n=i%14,m=(i*7)%15;
        Call(0x61dbb0,{entities.first},{P(&entities),P(data),P(data+n)});
        Call(0x605690,{cells.first},{P(&cells),P(data+7),P(data+7+m)});
    }
    void Copy(CommandData& v) {
        sticmd::Check(Call(0x61de70,{0,0,0,0,0,P(&v)},{P(this)})==P(this));
        sticmd::Check(entities.first!=v.entities.first && cells.first!=v.cells.first);
    }
    void Destroy() { Call(0x620880,{0,0,0,0,P(this)}); }
    void Trace() {
        sticmd::Show(type);
        sticmd::Raw(target,40);
        sticmd::Raw(extra,20);
        for (auto* v:{&entities,&cells}) {
            sticmd::Show(v->size());
            sticmd::Show((v->capacity-v->first)/4);
            for (U j=0;j<v->size();++j) sticmd::Show((*v)[j]);
        }
    }
};
struct CommandPair {
    U key,pad;
    CommandData value;
};
static_assert(sizeof(CommandData)==0x78 && sizeof(CommandPair)==0x80);
} // namespace cmd32
