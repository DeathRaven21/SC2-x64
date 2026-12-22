#include "frontend_scene.h"
#include "../scenedefaults_fixture.h"

namespace scenedefaults {
struct Original {
    static void Test(Trial t) {
        U pattern=t.i*1664525u+1013904223u;
        std::array<U,38> definition;
        definition.fill(pattern);
        auto p=P(definition.data());
        Check(Call(0xc04280,{p})==p);
        for (U i=0;i<27;++i) Check(definition[i]==(i==6?pattern:U(i==8)));
        definition.fill(pattern);
        constexpr U constructors[]{0xc041d0,0xc04220,0xc042e0};
        Check(Call(constructors[t.Kind()],{0,0,0,0,p})==p);
        for (U i=0;i<27;++i) Check(definition[i]==(i==6?pattern:U(i==8)));
        U alpha=t.Kind()?27:34;
        U color=t.Kind()==0?29:t.Kind()==1?30:33;
        U size=t.Kind()==0?37:t.Kind()==1?32:34;
        for (U i=27;i<definition.size();++i) {
            if (i>=size || (t.Kind() && i==color-1)) Check(definition[i]==pattern);
            else if (i!=alpha && i!=color && i!=36) Check(!definition[i]);
        }
        float opacity;
        std::memcpy(&opacity,&definition[alpha],4);
        frontend32::Control item;
        auto node=item.Address();
        std::string key=t.Key();
        Call(0xc04250,{0,0,P(key.c_str())},{node});
        key.clear();
        Call(0xc041c0,{node,U(t.Secondary())});
        Check(item.Name().c_str()==std::string(t.Key()));
        Fields(definition[8],definition[24],item.Flag(0x7a),definition[7],int(definition[26]),
               int(definition[23]),definition[color],opacity,!t.Kind() && definition[36],item.Name().c_str());
    }
};
} // namespace scenedefaults
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return scenedefaults::Run<scenedefaults::Original>(argc,argv);
}
