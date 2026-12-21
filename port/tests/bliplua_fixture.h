#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace bliplua {
using U=unsigned;
inline void Check(bool x) { if (!x) std::abort(); }

inline const char* setup=R"lua(
contact,source,expired={}, {}, {}
__blueprints={[3]={name='test3'}, [7]={name='test7'}}
local methods=moho.blip_methods
assert(methods[1] == entities)
function Test(ordinal,attached)
    local src=methods.GetSource(contact)
    assert((attached and src==source) or (not attached and src==nil))
    local bp=methods.GetBlueprint(contact)
    assert(bp==__blueprints[ordinal])
    result=bp.name .. (src and '+' or '-')
    local queries={'IsOnRadar','IsOnSonar','IsOnOmni','IsSeenNow','IsSeenEver','IsKnownFake','IsMaybeDead'}
    for _,side in ipairs({1,'SECOND',2,'FIRST'}) do
        for _,name in ipairs(queries) do
            local value=methods[name](contact,side)
            assert(type(value)=='boolean')
            result=result..(value and '1' or '0')
        end
    end
    if not checked then
        checked=true
        local messages={
            "Expected a game object. (Did you call with '.' instead of ':'?)",
            "Incorrect type of game object.  (Did you call with '.' instead of ':'?)",
            "Game object has been destroyed"
        }
        for i,obj in ipairs({{},source,expired}) do
            local ok,err=pcall(probe,obj)
            assert(not ok)
            assert(string.find(err,messages[i],1,true))
            result=result..':'..messages[i]
        end
    end
end
)lua";

struct Trial {
    U i;
    U Ordinal() const { return i&1 ? 3:7; }
    bool Attached() const { return (i&2)!=0; }
    U Index(U army) const { return army^((i>>7)&1); }
    U Flags(U army) const {
        return ((i*0x90601235u ^ 0xabb01d80u) & ~127u)
              | ((i*(army?37:1)+(army?29:0))&127u);
    }
    bool Visible(U army) const { return (i>>(army+2))&1; }
    std::string Program() const {
        return "Test("+std::to_string(Ordinal())+","+(Attached()?"true)":"false)");
    }
};

template<class Host>
int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    Host h;
    for (U i=0;i<n;++i) std::printf("%u %s\n",i,h.Test(Trial{i}).c_str());
    return 0;
}
} // namespace bliplua
