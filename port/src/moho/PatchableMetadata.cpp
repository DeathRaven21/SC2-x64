#include "PatchableMetadata.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UserLuaConsole.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject Import(lua_State* L) {
    auto ref=LuaImport(L,PatchableMetadata::Path);
    if (!ref.Push()) return {};
    LuaObject result(L,-1);
    lua_pop(L,1);
    return result;
}
std::string Text(const LuaObject& value) {
    if (!value.Push()) return {};
    auto* L=value.State();
    auto* text=lua_tostring(L,-1);
    std::string result=text?text:"";
    lua_pop(L,1);
    return result;
}
unsigned Rating(const LuaObject& row,const char* key) {
    auto value=LuaRawField(row,key);
    if (!value.Push()) return 0;
    auto* L=value.State();
    unsigned result=unsigned(LuaArgument(L,-1).ToInteger());
    lua_pop(L,1);
    return result;
}
void Pool(const LuaObject& data,const char* field,const char* season,PatchableMetadata::MapSet& into) {
    auto list=LuaRawField(LuaRawField(data,field),season);
    if (!LuaIsTable(list)) return;
    for (LuaTableIterator i(list);i;++i) {
        auto name=Text(i.Value());
        if (!name.empty()) into.insert(std::move(name));                        // 0xabf4d0
    }
}
unsigned Fold(unsigned char c) { return c>='A' && c<='Z' ? c+32u : c; }
} // namespace

bool PatchableMetadata::MapNameLess::operator()(const std::string& a,const std::string& b) const {
    // The original classic-locale comparison folds ASCII letters only.
    return std::lexicographical_compare(a.begin(),a.end(),b.begin(),b.end(),
        [](unsigned char x,unsigned char y) { return Fold(x)<Fold(y); });
}

const PatchableMetadata& PatchableMetadata::Get() {
    static const PatchableMetadata data(UserLuaConsole::Current().Get());
    return data;
}

PatchableMetadata::PatchableMetadata(lua_State* L) : PatchableMetadata(Import(L)) {}

PatchableMetadata::PatchableMetadata(const LuaObject& data) {
    if (!LuaIsTable(data)) return;
    Pool(data,"pc_ranked_maps","season_02",maps.ids[0]);
    Pool(data,"pc_unranked_maps","launch",maps.ids[1]);
    auto list=LuaRawField(data,"pc_matching_brackets");
    if (!LuaIsTable(list)) return;
    for (LuaTableIterator i(list);i;++i) {
        const auto& row=i.Value();
        if (!LuaIsTable(row)) continue;
        Bracket bracket;
        bracket.name=Text(LuaRawField(row,"name"));
        bracket.minimum=Rating(row,"min_rating");
        bracket.maximum=Rating(row,"max_rating");
        // No script field initializes the trailing byte. Keep it defined as zero.
        brackets.insert(std::move(bracket));                                  // 0xabf680
    }
}

bool PatchableMetadata::FindBracket(float rating,Bracket& result) const {
    // Iterate by unsigned minimum. Overlaps choose the first matching range.
    // Widen the float, keeping both unsigned bounds exact just as in x87.
    for (const auto& bracket:brackets)
        if (double(bracket.minimum)<=double(rating) && double(rating)<double(bracket.maximum)) {
            result=bracket;
            return true;
        }
    return false;
}
} // namespace Moho
