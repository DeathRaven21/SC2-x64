#pragma once
#include <string>

namespace Moho {
enum ECustomAIType : int {
    ECAIT_Range=0,ECAIT_Selection=1,ECAIT_String=3
};
enum ECustomAIDiff : int {
    ECAID_Easy=1,ECAID_Normal=2,ECAID_Hard=3,EACID_Cheat=4,ECAID_End=5
};

namespace UICustomAI {
void RegisterEnums();                                                          // 0xc327b0, 0xc32a90
std::string DifficultyName(ECustomAIDiff value);                               // 0xc32dd0
} // namespace UICustomAI
} // namespace Moho