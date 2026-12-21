#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace blueprint {
template<class Driver> int Run(int count) {
    Driver d;
    d.Metadata();
    for (int i=0;i<count;++i) {
        std::string name="bp"+std::to_string(i);
        if (i%2) name+="/fixture/longer_than_inline_storage";
        if (i%5==0) { name+='\0'; name+="truncated"; }
        d.Make(name);
        d.Trace();
        std::string source="input={extra=111";
        if (i%2==0) source+=",Description='A test description for this blueprint'";
        if (i%3==0) source+=",BlueprintOrdinal="+std::to_string(-i);
        if (i%5==0) source+=",Source='/fixtures/blueprint/test.bp'";
        if (i%7==0) source+=",BlueprintId='rewritten'";
        if (i%11==0) source+=",BlueprintOrdinal='invalid'";
        d.Run(source+"}");
        d.Load();
        d.Trace();
        d.Run("result=table.concat({input.BlueprintId,input.Description,input.Source,input.BlueprintOrdinal,input.extra},';')");
        std::printf(" %s",d.Result().c_str());
        const char* values[]{"{}","false","'text'","nil","{flag=1}"};
        d.Run(std::string("__blueprints=setmetatable({}, {__index=function() return {wrong=1} end}) ")+
              "generated="+values[i%5]+" __blueprints[input.BlueprintOrdinal]="+values[(i/5)%5]);
        for (int pass=0;pass<2;++pass) {
            d.Fetch();
            d.Run("result=type(value)..'/'..tostring(value==generated)..'/'..tostring(value==rawget(__blueprints,input.BlueprintOrdinal))");
            std::printf(" %s",d.Result().c_str());
        }
        d.Drop(i%2);
        std::puts("");
    }
    return 0;
}
} // namespace blueprint
