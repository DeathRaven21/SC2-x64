#include "../physicalbp_fixture.h"

namespace physicalbp {
using namespace bptest;
static U projectileType,propType;
void Setup(bool binary) {
    entitytest::Register();
    rules32::RegisterRules();
    for (U fn:{0x1069070,0x1069090,0x10690b0,0x10690d0,0x10690f0,0x1069120,
               0x10691c0,0x10691e0,0x1069200,0x1069220,0x1069240,0x1069260,0x1069290}) Call(fn);
    projectileType=Lookup(0x15377c0);
    propType=Lookup(0x1537a78);
    Call(0xb661b0);
    if (binary) return;
    Describe(0x1537730,0x08);
    Describe(0x1537760,0x38);
    Describe(0x1537790,0x8c);
    Describe(0x15377c0,0x280);
    Describe(0x15379c8,0x20);
    Describe(0x15379f4,0x08);
    Describe(0x1537a20,0x28);
    Describe(0x1537a4c,0x02);
    Describe(0x1537a78,0x1ec);
}
static U Create(U type,rules32::Rules& rules) {
    reftest::Text id;
    id.assign("initial",7);
    auto obj=P(std::calloc(1,Word(type+8)));
    auto fn=type==projectileType ? 0x5785a0 : 0x57a0e0;
    Check(Call(fn,{P(&rules),P(&id),0,0,obj})==obj);
    Check(Word(obj+4)==P(&rules) && Word(obj+0x1c)==7);
    CheckObject(obj,type);
    U ref[2]{};
    Call(type==projectileType ? 0x579d90 : 0x57b0d0,{obj,0,0,0,P(ref)});
    Check(ref[0]==obj && ref[1]==type);
    return obj;
}
std::string Apply(Environment& env,bool projectile,int pass) {
    rules32::Rules rules(projectile ? 0x48 : 0x40);
    if (pass>=0 && pass%7==2) rules.replacement="/new/location/asset.bp";
    auto t=projectile ? projectileType : propType;
    auto obj=Create(t,rules);
    auto result=bpdata::U32(env.Apply(obj,t));
    entitytest::trace.clear();
    Call(Slot(obj,3),{0,obj});
    result+=env.Snapshot(obj,t);
    if (pass>=0) {
        Call(0x405770,{0,obj+0x158},{P("/skip"),5});
        Call(Slot(obj,3),{0,obj});
        result+=env.Snapshot(obj,t);
    }
    Call(Slot(obj,2),{0,obj},{1});
    return result+bpdata::U32(rules.resolves)+rules.resolved+entitytest::trace;
}
void Archive(int n) {
    catalogtest::Driver projectile(projectileType,0x48,Create);
    catalogtest::Run(projectile,n,false,"projectile32.tmp");
    catalogtest::Driver prop(propType,0x40,Create);
    catalogtest::Run(prop,n,false,"prop32.tmp");
}
void Finish() {
    for (U key:{0x1537730,0x1537760,0x1537790,0x15377c0,0x15379c8,0x15379f4,0x1537a20,0x1537a4c,0x1537a78})
        ReleaseType(Lookup(key));
    for (U a:{0x109fbb0,0x109fb80,0x109fb20,0x109fac0,0x109fa60,0x109fa00,0x109f9a0,0x109f950,0x109f920,
              0x109f8c0,0x109f860,0x109f800,0x109f7a0}) Call(a);
    entitytest::Shutdown();
}
} // namespace physicalbp

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return physicalbp::Run(argc,argv);
}
