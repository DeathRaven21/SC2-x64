#include "MauiHistogram.h"
#include "MauiChildLua.h"
#include "ScriptColor.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include "gpg/Log.h"

namespace Moho {
// 0x5a6880 copies a freshly constructed row through x87. The assignment
// paths in 0x5a2770 use byte copies and retain signaling payloads.
MauiHistogramSeries::MauiHistogramSeries(const MauiHistogramSeries& src)
    : color(src.color),samples(src.samples) {
    for (float& value:samples) value=gpg::LoadX87(value);
}

void CMauiHistogram::RegisterReflection() {
    maui_lua::RegisterChildType<CMauiHistogram>("CMauiHistogram",".?AVCMauiHistogram@Moho@@");
}
gpg::RType* CMauiHistogram::GetClass() const { return gpg::RTYPE_Of<CMauiHistogram>(); }
gpg::RRef CMauiHistogram::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiHistogram::CMauiHistogram(const LuaObject& table,CMauiControl* parent)
    : CMauiControl(table,parent,"group") {                                     // 0x138f684, also used by CMauiGroup
    RegisterReflection();
}
void CMauiHistogram::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("CMauiHistogram");
}
void CMauiHistogram::AddSeries(const MauiHistogramSeries& s) {
    InsertSeries(mSeries.size(),s);
}
void CMauiHistogram::InsertSeries(std::size_t index,const MauiHistogramSeries& s) {
    const auto size=mSeries.size();
    if (index>size) throw std::out_of_range("histogram series");
    if (size==mSeries.capacity()) {
        std::vector<MauiHistogramSeries> next;
        next.reserve(SimVectorAppendCapacity<20>(size));
        for (std::size_t i=0;i<size+1;++i)
            next.emplace_back(i==index ? s:mSeries[i-(i>index)]);
        mSeries.swap(next);
    } else if (index==size) mSeries.emplace_back(s);
    else {
        MauiHistogramSeries saved(s);
        mSeries.emplace_back(mSeries.back());
        auto begin=mSeries.begin();
        std::copy_backward(begin+index,begin+size-1,begin+size);
        mSeries[index]=saved;
    }
}
void CMauiHistogram::EraseSeries(std::size_t first,std::size_t last) {
    if (first>last || last>mSeries.size()) throw std::out_of_range("histogram series");
    auto begin=mSeries.begin()+first;
    if (first!=last) {
        auto end=std::copy(mSeries.begin()+last,mSeries.end(),begin);
        mSeries.erase(end,mSeries.end());
    }
}

namespace {
CMauiHistogram& Histogram(lua_State* L) { return *ani_lua::Require<CMauiHistogram>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int SetXIncrement(lua_State* L) { Histogram(L).SetXIncrement(LuaArgument(L,2).ToInteger());return Self(L); }
int SetYIncrement(lua_State* L) { Histogram(L).SetYIncrement(LuaArgument(L,2).ToInteger());return Self(L); }

int SetData(lua_State* L) {
    Histogram(L);
    if (!lua_istable(L,2)) return Self(L);
    const auto rows=LuaLength(L,2);
    for (unsigned i=0;i<rows;++i) {
        lua_rawgeti(L,2,int(i+1));
        if (!lua_istable(L,-1)) throw LuaRuntimeError("Attempt to index non-table value");
        MauiHistogramSeries series;
        lua_pushliteral(L,"color");
        lua_rawget(L,-2);
        if (lua_type(L,-1)==LUA_TSTRING) {
            std::uint32_t color=0;
            if (SCR_ParseColor(lua_tostring(L,-1),color)) series.color=color;
        }
        lua_pop(L,1);
        lua_pushliteral(L,"data");
        lua_rawget(L,-2);
        for (unsigned j=0;j<LuaLength(L,-1);++j) {
            if (!lua_istable(L,-1)) throw LuaRuntimeError("Attempt to index non-table value");
            lua_rawgeti(L,-1,int(j+1));
            series.samples.push_back(LuaArgument(L,-1).ToNumber());
            lua_pop(L,1);
        }
        lua_pop(L,2);
        // 0x99bf6c releases each temporary row without calling AddSeries.
        // Existing native data survives the Lua call, including an empty list.
    }
    return Self(L);
}

using ani_lua::Invoke;
const LuaBinding methods[]{
    {"SetXIncrement","SetXIncrement(int)",Invoke<SetXIncrement>},
    {"SetYIncrement","SetYIncrement(int)",Invoke<SetYIncrement>},
    {"SetData","SetData(dataTable)",Invoke<SetData>},
};
} // namespace

void MAUI_RegisterHistogramMethods(lua_State* L) {
    maui_lua::RegisterChildMethods<CMauiHistogram>(L,"CMauiHistogram","moho.histogram_methods",
        "InternalCreateHistogram","InternalCreateHistogram(luaobj,parent) -- For internal use by CreateHistogram()",
        methods,std::size(methods));
}
} // namespace Moho
