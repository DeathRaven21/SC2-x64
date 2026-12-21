#pragma once
#include "blueprint_vm.h"

namespace rulefx {
template<class Driver> int Run(unsigned count) {
    static constexpr const char* names[]{"TrailEmitter","Emitter","Beam"};
    for (unsigned i=0;i<count;++i) {
        unsigned kind=i%3;
        std::string fn=std::string("Register")+names[kind]+"Blueprint";
        std::string id=(i/3%2 ? "/FX/" : "A")+std::to_string(i);
        if (i/6%2) id+="\\\\folder-with-a-long-name";
        std::string line="input={BlueprintId='Prefix/Mods/"+id+"',Lifetime="+std::to_string(i+2)+
            ",LowFidelity=false,Texture='fx/texture.dds',RepeatTexture='fx/repeating texture',"
            "Thickness=13,EmitIfVisible=true,Extra=123} ";
        if (i/12%2)
            line+="setmetatable(input,{__index={LODCutoff=321,Size=10}}) ";
        Driver session("__active_mods={{shadowdir='unused'},{shadowdir='mods/'}} "+line+fn+"(input)");
        auto result=session.Record(kind);
        session.Exec("input={BlueprintId='"+id+"',LODCutoff=9} "+fn+"(input)");
        result+=session.Record(kind);
        session.Exec("input={BlueprintId='another_"+std::to_string(i)+"',Lifetime=11} "+fn+"(input)");
        result+=session.Record(kind);
        bptest::Print(result,false);
    }
    return 0;
}
}
