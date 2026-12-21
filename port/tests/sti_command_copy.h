#pragma once
#include "../src/moho/STICommand.h"
#include "sticommand_fixture.h"
#include "float_fixture.h"

namespace sticmd {
using namespace Moho;
inline void Fill(SSTICommandVariableData& v,U i) {
    Sample s(i);
    v.mType=EUnitCommandType(s.type);
    std::memcpy(&v.mTarget,s.target,20);
    std::memcpy(&v.mSecondaryTarget,s.target+5,20);
    v.mUnknown60=int(s.extra[0]);
    v.mUnknown64=int(s.extra[1]);
    v.mUnknown68=floats::FromBits(s.extra[2]);
    v.mUnknown6C=floats::FromBits(s.extra[3]);
    v.mUnknown70=s.tag;
    EntId ids[14];
    SOCellPos cells[15];
    for (U k=0;k<14;++k) ids[k]={Value(i,k)};
    for (U k=0;k<15;++k) {
        U raw=Value(i,k+7);
        std::memcpy(&cells[k],&raw,sizeof(raw));
    }
    v.mEntities.InsertRange(v.mEntities.end(),ids,ids+i%14);
    v.mCells.InsertRange(v.mCells.end(),cells,cells+(i*7)%15);
}
inline void Trace(const SSTICommandVariableData& v) {
    Show(v.mType);
    Raw(&v.mTarget,20);
    Raw(&v.mSecondaryTarget,20);
    Show(v.mUnknown60);
    Show(v.mUnknown64);
    Show(floats::Bits(v.mUnknown68));
    Show(floats::Bits(v.mUnknown6C));
    Show(v.mUnknown70);
    Show(U(v.mEntities.size()));
    Show(U(v.mEntities.capacity()));
    for (auto id:v.mEntities) Show(id.value);
    Show(U(v.mCells.size()));
    Show(U(v.mCells.capacity()));
    for (auto& cell:v.mCells) Raw(&cell,4);
}
} // namespace sticmd
