#pragma once
#include "GameSessionManager.h"
#include "GSMDataCopy.h"
#include "SimVectorInsert.h"

namespace Moho::gsm::launch {
using Armies=std::vector<GameSessionManager::ArmyGroup>;
inline auto InsertArmy(Armies& rows,std::size_t index,const Armies::value_type& entry) {
    return SimVectorInsert<0x34>(rows,index,entry);                         // 0xadda00, 0xade910
}
inline auto InsertName(std::vector<std::string>& rows,std::size_t index,const std::string& value) {
    // The original four-byte slot owns a C string, including null for "".
    return SimVectorInsert<4>(rows,index,std::string(value.c_str()));        // 0xadf3c0
}
inline auto InsertHuman(std::vector<GSMPlayerData*>& rows,std::size_t index,GSMPlayerData* player) {
    return SimVectorInsert<4>(rows,index,player);                           // 0xadf780
}
inline auto InsertRemote(std::vector<GSMPlayerData>& rows,std::size_t index,const GSMPlayerData& player) {
    auto first=rows.size()==rows.capacity()?0:index;
    auto inserted=SimVectorInsert<0xa4>(rows,index,player);                 // 0xade100, 0xadfac0
    for (;first<rows.size();++first) RoundPlayer(rows[first]);
    return inserted;
}
} // namespace Moho::gsm::launch
