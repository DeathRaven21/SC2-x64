#pragma once
#include "blueprint_data.h"
#include <algorithm>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>
#include <vector>

namespace bpdata {

inline std::string U32(uint32_t n) {
    return {reinterpret_cast<const char*>(&n),4};
}
inline std::string Text(std::string_view s) { return U32(uint32_t(s.size()))+std::string(s); }
inline std::string Number(float n) { return std::string("\x02")+std::string(reinterpret_cast<const char*>(&n),4); }
inline std::string Table(std::vector<std::string> rows) {
    std::sort(rows.begin(),rows.end());
    auto result="\x05"+U32(uint32_t(rows.size()));
    for (const auto& row:rows) result+=row;
    return result;
}

// Serialize a table back from the VM. Sorting rows gives both implementations
// a canonical, byte-for-byte result independent of the table's hash order.
inline std::string Export(State L,int index) {
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
    switch (lua_type(L,index)) {
    case LUA_TBOOLEAN: return lua_toboolean(L,index) ? "\x03" : "\x04";
    case LUA_TNUMBER: return Number(lua_tonumber(L,index));
    case LUA_TSTRING: {
        size_t n;
        const char* bytes=lua_tolstring(L,index,&n);
        return "\x01"+Text({bytes,n});
    }
    case LUA_TTABLE: break;
    default: Check(false);
    }
#else
    uint32_t bad=0;
    auto* slot=reinterpret_cast<uint32_t*>(Call(0x41af80,{},{L,uint32_t(index),P(&bad)}));
    Check(!bad);
    switch (slot[0]) {
    case 1: return slot[1] ? "\x03" : "\x04";
    case 3: return "\x02"+U32(slot[1]);
    case 4: {
        auto* str=reinterpret_cast<uint32_t*>(slot[1]);
        return "\x01"+Text({reinterpret_cast<const char*>(str+2),str[0]});
    }
    case 5: break;
    default: Check(false);
    }
#endif
    Check(index==-1);
    std::vector<std::string> rows;
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
    lua_pushnil(L);
    while (lua_next(L,-2)) {
#else
    Call(0x4e3b40,{},{L});
    while (Call(0x46f400,{},{L,uint32_t(-2)})) {
#endif
        auto key=Export(L,-2);
        rows.push_back(key+Export(L,-1));
        Stack{L}.Pop(1);
    }
    return Table(std::move(rows));
}

inline int Run(State state,int argc,char** argv) {
    Stack stack{state};
    std::string path,kind;
    if (argc>1 && std::string_view(argv[1])=="--input") {
        _setmode(_fileno(stdin),_O_BINARY);
        _setmode(_fileno(stdout),_O_BINARY);
        while (Read(stdin,state,path,kind)) {
            auto result=Text(path)+Text(kind)+Export(state,-1);
            stack.Pop(1);
            result=U32(uint32_t(result.size()))+result;
            if (std::fwrite(result.data(),1,result.size(),stdout)!=result.size()) return 4;
            std::fflush(stdout);
        }
        return 0;
    }
    int count=argc>1 ? std::atoi(argv[1]) : 128;
    for (int i=0;i<count;++i) {
        std::string name="fixture_"+std::to_string(i)+".bp";
        auto table=Table({"\x01"+Text("Name")+"\x01"+Text(std::string_view("a\0b",3)),
                          Number(1)+Number(float(i)/3),
                          "\x01"+Text("Nested")+Table({Number(2)+"\x03",Number(1)+"\x04"})});
        auto bytes=Text(name)+Text("FixtureBlueprint")+table;
        Reader(state,bytes).Push(path,kind);
        Check(Export(state,-1)==table && path==name && kind=="FixtureBlueprint");
        stack.Pop(1);
        std::printf("%s %s %d\n",path.c_str(),kind.c_str(),int(bytes.size()));
        bytes.resize(i%bytes.size());
        try {
            Reader(state,bytes).Push(path,kind);
            return 5;
        } catch (const std::runtime_error&) {
            Check(stack.Top()==0);
        }
    }
    return 0;
}
} // namespace bpdata
