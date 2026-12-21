#pragma once

namespace Moho {
class Unit;
// Lua construction callbacks receive the other unit's script table, with
// an optional build mode or layer following it. A missing builder is nil.
void NotifyBuildUnit(Unit&,const char* method,Unit* other,const char* text=nullptr);
void NotifyBuildProgress(Unit&,const char* method,Unit* other,float previous,float current);
} // namespace Moho
