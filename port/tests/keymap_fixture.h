#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace keymap {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* commands[]={"IN_BindKey","IN_DumpKeyBindings","IN_SetKeyName","IN_DumpKeyNames"};
constexpr const char setup[]=R"(
trace=''
function import(name)
    trace=trace..'['..name..']'
    if name=='/lua/keymap/keyNames.lua' then
        if missing then return nil end
        if indirect then return setmetatable({},{__index={keyNames={['4A']='Indirect'}}}) end
        return {keyNames={
            ['10']='Shift',['11']='Ctrl',['12']='Alt',['00']='Zero',['41']='A',['42']='B',
            ['43']='C',['44']='LongUnmodifiedKeyName',['45']='E',['FF']='Last',['100']='OutOfRange'
        }}
    end
    if name=='/lua/keymap/keymapper.lua' then
        return {GetKeyMappings=function(...)
            trace=trace..'GET'..select('#',...)
            if empty then return false end
            return {A={action='probe short'},B={action='probe long_and_repeatable',keyRepeat=true},
                ['Shift-C']={action='probe shift'},['Ctrl-Alt-A']={action='probe mixed',keyRepeat=false}}
        end}
    end
end
)";
inline void Message(const char* s) { std::printf(" {%s}",s); }
inline void Return(bool shift,bool control,bool alt) { std::printf(" RETURN%d%d%d",shift,control,alt); }

struct Event {
    U type=11,raw=65,key=65,mod=0,flags=0;
    bool skipped=false,disabled=false;
    U focus=0;
    bool Shift() const { return mod&1; }
    bool Control() const { return mod&2; }
    bool Alt() const { return mod&4; }
};
template<class Runner> int Run(int count) {
    Runner h;
    h.Run(setup);
    h.Run("missing=true");
    h.Init();
    h.Command("IN_DumpKeyNames");
    h.Run("missing=false empty=true");
    h.Load();
    h.Command("IN_DumpKeyBindings");
    h.Run("empty=false");
    h.Init();
    h.Trace();
    h.Command("IN_DumpKeyNames");
    for (const char* s:{"IN_BindKey","IN_SetKeyName","IN_SetKeyName 100 Bad","IN_SetKeyName FF a",
                        "IN_SetKeyName 2a LongSpareKeyForTesting","IN_SetKeyName 40 Last",
                        "IN_BindKey Zero probe unbound","IN_BindKey UnknownKey probe unknown","IN_BindKey E probe one two three",
                        "IN_DumpKeyBindings"}) h.Command(s);
    for (const char* s:{"","a","b","Zero","alt-Ctrl-lAsT","cTrL-SHIFT-Alt-E",
                        "Shift-Alt-ExtendedModifierName-Ctrl-SHIFT-LongUnmodifiedKeyName",
                        "Shift--shift-x","Unrecognized-A","LongSpareKeyForTesting","-ctrl--A-"})
        h.Query(s);
    h.Run("IN_AddKeyMapTable(false) IN_RemoveKeyMapTable(false)");
    h.Run("IN_AddKeyMapTable({C={action='probe zero',keyRepeat=0},Last={action='probe str',keyRepeat=''}})");
    h.Key({11,67,13,0,0x40000000});
    h.Key({11,255,13,0,0x40000000});
    h.Run("IN_AddKeyMapTable({B={action='probe rebind',keyRepeat=false},E={action='probe set',keyRepeat=true}})");
    h.Command("IN_DumpKeyBindings");
    h.Key({11,66,13,0,0x40000000});
    h.Key({11,69,13,0,0x40000000});
    h.Run("IN_RemoveKeyMapTable({E=1,B=false})");
    h.Key({11,66,13,0,0x40000000});
    h.Command("IN_DumpKeyBindings");
    h.Run("IN_ClearKeyMap()");
    h.Command("IN_DumpKeyBindings");
    h.Load();
    h.Command("IN_SetKeyName 10 Umschalt");
    h.Query("Umschalt-A");
    h.Query("Shift-A");
    h.Command("IN_SetKeyName 10 Shift");
    for (U m=0;m<8;++m) {
        h.Key({11,13,13,m});
        h.Key({11,126,126,m});
        h.Key({11,126,126,m,0,false,true});
        h.Key({11,126,126,m,0,true,false});
        h.Key({11,13,13,m,0x40000000});
        h.Key({11,65,13,m,0,false,false,1});
        h.Key({11,65,13,m,0,false,false,2});
        h.Key({10,65,13,m});
        h.Key({9,65,13,m});
    }
    std::putchar('\n');
    // Mixed ascending and shuffled keys, nested table copies, overlapping
    // erase ranges, missing keys, repeat retention and complete rebuilds.
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        if (i%61==0) {
            h.Run("IN_ClearKeyMap()");
            h.Load();
            h.Run("local t={} for i=128,191 do t[string.format('Unknown%02X',i)]={action='probe n'..i,keyRepeat=true} end IN_AddKeyMapTable(t)");
        }
        U j=(U(i)*29+13)&63;
        char key[64],script[256];
        std::snprintf(key,sizeof key,"%s%s%sUnknown%02X",i%2?"Ctrl-":"",i%3?"":"Alt-",i%5?"":"Shift-",128+j);
        h.Query(key);
        std::snprintf(script,sizeof script,"IN_AddKeyMapTable({['%s']={action='probe #%d',keyRepeat=%s}})",key,i,i%4?"true":"false");
        h.Run(script);
        Event e{11,128+j,13,U((i%2?2:0)|(i%3?0:4)|(i%5?0:1)),U(i)*71321};
        h.Key(e);
        e.flags|=0x40000000;
        h.Key(e);
        std::snprintf(script,sizeof script,"IN_RemoveKeyMapTable({['Unknown%02X']=true,['Unknown%02X']=false})",128+j,128+((j+7)&63));
        h.Run(script);
        h.Key(e);
        if (!(i%31)) h.Command("IN_DumpKeyBindings");
        h.Key({11,U(65+i%5),13,U(i%8),U(i%11==0?0x40000000:0),i%19==5,i%13==1,U(i%17<3?i%17:0)});
        std::putchar('\n');
    }
    h.Run("indirect=true");
    h.Load();
    h.Query("Indirect");
    h.Trace();
    return 0;
}
} // namespace keymap
