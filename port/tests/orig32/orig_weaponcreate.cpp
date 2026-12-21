#include "weapon_script.h"
#include "unit_runtime.h"
#include "entity_category.h"
#include "../weaponcreate_fixture.h"

namespace weaponcreate {
using bvser32::Word;
using category32::Category;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void SetText(U address,const char* text) {
    Word(address+24)=15;
    Call(0x405770,{0,address},{P(text),U(std::strlen(text))});
}
struct Rules {
    U* vt=methods;
    U methods[52]{},reply=0;
    Category category{};
    static U __thiscall Find(Rules* r,reftest::Text* name) {
        std::printf("(%s)",reftest::Data(*name));return r->reply;
    }
    static Category* __thiscall Lookup(Rules* r,const char* name) {
        std::printf("{%s}",name);return &r->category;
    }
    static Category* __thiscall Parse(Rules* r,Category* out,const char* name) {
        std::printf("<%s>",name);
        out->Init();out->helper=P(r);
        out->Add(U(std::strlen(name)));out->Add(128+U(name[0]));
        return out;
    }
    Rules() {
        methods[0x48/4]=P(reinterpret_cast<void*>(Find));
        methods[0xc8/4]=P(reinterpret_cast<void*>(Lookup));
        methods[0xcc/4]=P(reinterpret_cast<void*>(Parse));
        category.Init();category.helper=P(this);category.Add(63);category.Add(251);
    }
    ~Rules() { category.Reset(); }
};
struct Original {
    script32::State vm;
    unit32::Unit unit;
    Rules rules;
    U shell[0x200/4]{},sim[0xb70/4]{},body[0x900/4]{},bp[0x3c0/4]{};
    U attacker[0xb0/4]{},a=P(attacker),u=unit.Obj(),b=P(bp);
    Original() {
        Word(0x18cebbc)=0x7fc00000;Word(0x18f9ab8)=0;
        Check(!vm.Run(setup));
        U original=Word(u+8);
        Call(0x4fb060,{},{u+8});Word(u+8)=original;
        scripttask32::Attach(vm,u+8,"unit");
        Word(u+0x19c)=P(body);Word(u+0x1ac)=P(sim);Word(P(sim)+0x8cc)=P(&rules);
        Call(0x6936c0,{},{a});Word(a+0x40)=u;Word(u+0x848)=a;
        Word(b+0x84)=6;Word(b+0x100)=Bits(1);
    }
    void Empty() {
        weaponunit32::Weapon raw;
        U w=raw.Obj();
        Call(0x7dcff0,{},{w});
        Check(!Word(w+0x44) && !Word(w+0x48) && !Word(w+0x4c) && !Word(w+0x50));
        Check(!Word(w+0x54) && !Word(w+0x58) && !Word(w+0x5c) && !Word(w+0x7c));
        Check(Word(w+0x98)==U(-1) && Word(w+0x10c)==0x01000000 && !Word(w+0x194));
        SetText(w+0xf0,"Large damage type to release");
        Call(0x7dd1e0,{0,0,0,0,w+0xa4});
        Check(Word(w+0x108)==15 && !Word(w+0x104));
        Call(0x7dd1c0,{0,w},{0});
    }
    void CategoryTrace(U pos) {
        auto& c=*reinterpret_cast<Category*>(pos);
        Check(c.helper==P(&rules));Print(c.first);
        for (U* p=c.begin;p!=c.end;++p) Print(*p);
        std::putchar('/');
    }
    void Run(const Sample& s) {
        Byte(u+0x9b2)=0;Word(u+0x154)=s.layer;
        rules.reply=s.found?P(shell):0;
        Byte(b+0x12d)=s.disabled;Byte(b+0x130)=s.manual;Byte(b+0x140)=s.validate;
        Word(b+0xc0)=Bits(s.randomness);Word(b+0xdc)=Bits(s.radius);
        SetText(b+0x60,s.path);SetText(b+0x2b0,s.damage);SetText(b+0x2e8,s.name);
        SetText(b+0x304,"");SetText(b+0x320,"");
        SetText(b+0x33c,s.deny);SetText(b+0x358,s.allow);
        reftest::Text texts[3];
        for (U i=0;i<s.count;++i) texts[i].assign(names[i],std::strlen(names[i]));
        Word(b+0x3b0)=P(texts);Word(b+0x3b4)=P(texts+s.count);
        U head[6]{},node[6]{P(head),P(head),P(head),1,s.mask};
        Byte(P(head)+0x15)=1;head[1]=P(node);Word(b+0x1d4)=P(head);
        weaponunit32::Weapon raw;
        U w=raw.Obj();
        Check(Call(0x7dd210,{0,a},{w,b,s.index})==w);
        Check(Word(w+0x44)==P(sim) && Word(w+0x48)==b && Word(w+0x50)==a && Word(w+0x54)==u);
        U task=Word(w+0x58),thread=Word(task+12);
        Check(Word(thread+12)==a+0x54 && Word(task+28)==u && Word(task+32)==w);
        Print(U(Word(w+0x4c)==P(shell)));Print(U(Byte(thread+0x18)));Print(U(Byte(u+0x9b2)));
        for (U off:{0x5c,0x7c,0x90,0x94,0x98,0xcc,0x10c}) Print(Word(w+off));
        std::printf("[%s|%s]",reftest::Data(*reinterpret_cast<reftest::Text*>(w+0x180)),
                    reftest::Data(*reinterpret_cast<reftest::Text*>(w+0xf0)));
        CategoryTrace(w+0x110);CategoryTrace(w+0x138);
        for (U p=Word(w+0x164);p!=Word(w+0x168);p+=40) CategoryTrace(p);
        Check(taskcounts32::Count(0x7e71b0)==1 && taskcounts32::Count(0x4ff250)==1);
        Call(0x7dd1c0,{0,w},{0});
        Call(0x408ec0,{0,a+0x54});
        Check(!taskcounts32::Count(0x7e71b0) && !taskcounts32::Count(0x4ff250));
        Check(!vm.Top());
        U L=vm.Get();Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});Check(!vm.Run("result=''"));
        for (U off:{0x60,0x2b0,0x2e8,0x304,0x320,0x33c,0x358}) Call(0x4034a0,{0,b+off});
    }
    ~Original() {
        Call(0x693990,{},{a});
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace weaponcreate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=weaponcreate::Cases<weaponcreate::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}