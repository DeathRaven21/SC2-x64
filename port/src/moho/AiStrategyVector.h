#pragma once
#include "AiSkirmishStrategicManager.h"
#include "SimVectorCount.h"
#include "gpg/RVectorType.h"
#include <algorithm>
#include <vector>

namespace Moho::strategy_vector {
using Evaluation=AiSkirmishStrategicManager::AttackTarget;

// The original copy loops leave the integer fields intact. Each written
// float goes through FLD/FSTP, including moved entries during insertion.
inline void Convert(AiSkirmishDefensivePoint*) {}
inline void Convert(AiSkirmishIntelData& entry) {                             // 0x96b530
    entry.mPosition=LoadPosition(entry.mPosition);
}
inline void Convert(Evaluation& entry) {                                     // 0x96ebf0
    entry.position=LoadPosition(entry.position);
    entry.priority=gpg::LoadX87(entry.priority);
    entry.distance=gpg::LoadX87(entry.distance);
    entry.threat=gpg::LoadX87(entry.threat);
}

template<class T> void Reserve(std::vector<T>& data,std::size_t n) {          // 0x96a030, 0x96a5d0, 0x96ab00
    SimVectorCount<gpg::VectorSlotBytes<T>>(n);
    if (n<=data.capacity()) return;
    data.reserve(n);
    for (auto& entry:data) Convert(entry);
}

template<class T> void Insert(std::vector<T>& data,std::size_t at,std::size_t count,
                              const T& entry) {                               // 0x96a1b0, 0x96a780, 0x96aca0
    if (at>data.size()) throw std::out_of_range("strategy point index");
    if (!count) return;
    constexpr auto width=gpg::VectorSlotBytes<T>;
    auto size=SimVectorCount<width>(data.size()+SimVectorCount<width>(count));
    auto saved=entry;
    if (size>data.capacity()) {
        auto growth=data.capacity()+data.capacity()/2;
        Reserve(data,growth<=0xffffffffu/width ? std::max(size,growth):size);
    }
    data.insert(data.begin()+at,count,saved);
    for (auto i=at;i<data.size();++i) Convert(data[i]);
}

template<class T> void Append(std::vector<T>& data,const T& entry) {          // 0x967e60, 0x968070, 0x968310
    if (data.size()==data.capacity()) Insert(data,data.size(),1,entry);
    else {
        data.push_back(entry);
        Convert(data.back());
    }
}

template<class T> void Assign(std::vector<T>& dest,const std::vector<T>& src) { // 0x96d430, 0x96d600, 0x968150
    if (&dest==&src) return;
    SimVectorCount<gpg::VectorSlotBytes<T>>(src.size());
    dest=src;
    for (auto& entry:dest) Convert(entry);
}

// The vector reader constructs each record on the stack and appends it
// through the same x87 copy path as a live scout or attack point.
template<class T> void Load(gpg::ReadArchive& archive,void* p) {
    std::vector<T> values;
    unsigned count=0;
    archive.ReadUInt(&count);
    Reserve(values,count);
    for (unsigned i=0;i<count;++i) {
        T entry{};
        gpg::RRef owner{};
        archive.Read(gpg::RTYPE_Of<T>(),&entry,&owner);
        Append(values,entry);
    }
    values.swap(*static_cast<std::vector<T>*>(p));
}

template<class T> void Resize(void* p,unsigned n) {
    auto& values=*static_cast<std::vector<T>*>(p);
    if (n>values.size()) Insert(values,values.size(),n-values.size(),T{});
    else values.resize(n);
}
} // namespace Moho::strategy_vector

namespace gpg {
template<> inline void RVectorType<Moho::AiSkirmishDefensivePoint*>::SetCount(void* p,unsigned n) const {
    Moho::strategy_vector::Resize<Moho::AiSkirmishDefensivePoint*>(p,n);        // 0x968640
}
template<> inline void RVectorType<Moho::AiSkirmishIntelData>::SetCount(void* p,unsigned n) const {
    Moho::strategy_vector::Resize<Moho::AiSkirmishIntelData>(p,n);             // 0x9688d0
}
template<> inline void RVectorType<Moho::strategy_vector::Evaluation>::SetCount(void* p,unsigned n) const {
    Moho::strategy_vector::Resize<Moho::strategy_vector::Evaluation>(p,n);      // 0x968d90
}
template<> inline void RVectorType<Moho::AiSkirmishIntelData>::Load(ReadArchive* a,void* p,int,RRef*) {
    Moho::strategy_vector::Load<Moho::AiSkirmishIntelData>(*a,p);             // 0x9697c0
}
template<> inline void RVectorType<Moho::strategy_vector::Evaluation>::Load(ReadArchive* a,void* p,int,RRef*) {
    Moho::strategy_vector::Load<Moho::strategy_vector::Evaluation>(*a,p);      // 0x969be0
}
} // namespace gpg
