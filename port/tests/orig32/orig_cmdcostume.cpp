#include "command_build.h"
#include "vector_length.h"
#include "spatial_entities.h"
#include "../cmdcostume_fixture.h"

namespace cmdcostume {
using bvser32::Word;
using bvser32::Slot;
using cmdlist32::Bind;
using reftest::Text;
static U taskType,owner,animation;

static void __thiscall RefreshUnit(void* unit) {
    Check(P(unit)==owner);Refresh();
}
static bool __stdcall Animate(U state,const char* name,int first,const char* second,int last) {
    Check(state==animation);Animation(name,first,second,last);return true;
}

struct Vector {
    U proxy=0,start=0,end=0,cap=0;
    void Point(U p,U bytes) { start=p;end=cap=p+bytes; }
};
static void Assign(Text& t,const std::string& s) { t.assign(s.c_str(),s.size()); }
struct Texts {
    Text values[6];
    Vector v;
    void Fill(const Strings& strings) {
        Check(strings.size()<=6);
        for (U i=0;i<strings.size();++i) Assign(values[i],strings[i]);
        v.Point(P(values),U(strings.size())*sizeof(Text));
    }
};
struct Entry {
    Text name;
    Vector required,excluded,buffs;
};
struct CostumeData {
    U base[0x60/4]{};
    Text mesh;
    Vector categories;
};
struct SetData {
    U base[0x60/4]{};
    Vector entries;
};
static_assert(sizeof(Entry)==0x4c);
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits=0;
    CostumeData first,second;
    SetData set,empty;
    Texts req,extra,blocked,blocked2,head,cape;
    Entry entries[5];
    static U __thiscall Lookup(Rules* r,const char* name) {
        r->bits=Query(name)?32:0;
        return P(r->category);
    }
    static U __thiscall Find(Rules* r,const Text* id) {
        int index=Costume(reftest::Data(*id));
        return !index?0:index==1?P(&r->first):P(&r->second);
    }
    static U __thiscall FindSet(Rules* r,const Text* id) {
        int index=Set(reftest::Data(*id));
        return !index?0:index==1?P(&r->set):P(&r->empty);
    }
    explicit Rules(bool mesh) : vt(methods) {
        methods[44]=P(reinterpret_cast<void*>(Find));
        methods[45]=P(reinterpret_cast<void*>(FindSet));
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=1;category[4]=P(&bits);category[5]=P(&bits)+4;
        head.Fill({"Head","Shoulder ornament"});cape.Fill({"Cape"});
        first.categories=head.v;second.categories=cape.v;
        if (mesh) Assign(first.mesh,"mesh");
        Assign(second.mesh,"body");
        req.Fill({"UNIT"});extra.Fill({"UNIT","ARMOR"});
        blocked.Fill({"BLOCK"});blocked2.Fill({"ARMOR","UNIT"});
        Assign(entries[0].name,"Skin\\A");entries[0].required=req.v;entries[0].excluded=blocked.v;
        Assign(entries[1].name,"Mesh_With_A_Long_ID");entries[1].required=extra.v;
        Assign(entries[2].name,"skin/a");entries[2].excluded=blocked2.v;
        Assign(entries[3].name,"missing");
        Assign(entries[4].name,"Skin/A");entries[4].required=blocked.v;
        set.entries.Point(P(entries),sizeof(entries));
    }
};

// 7b0e5e is the landing pad after failing to copy a string into a set
// node. Its only frame input is the raw allocation at [ebp-0x14]. Use
// the runner's paired delete and check both null rethrow arguments.
__attribute__((naked)) static U __cdecl Rollback(U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tpushl %ebx\n\tsubl $16,%esp\n\t"
                     "movl 8(%ebp),%edx\n\tmovl %edx,-20(%ebp)\n\t"
                     "movl $0x7b0e5e,%eax\n\tcall *%eax\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                     "testl %edx,%edx\n\tsetz %al\n\tmovl -4(%ebp),%ebx\n\tleave\n\tret");
}
static void Storage() {
    U tree[3]{};
    Check(Call(0x7b04a0,{0,0,0,0,P(tree)})==P(tree));
    Text t;
    for (auto key:{"e","a","b","j","k","h","g","d","c","f","i","a","h"}) {
        Assign(t,key);
        U out[2]{};
        Call(0x7b04e0,{P(&t)},{P(tree),P(out)});
        Show(out[1]&255);
    }
    Show(tree[2]);
    Call(0x7a8630,{0,P(tree)},{Word(tree[1]+4)});
    Call(0xbbc8a0,{},{tree[1]});
    Vector dst,source;
    U sample[6]{1,2,3,4,5,6};
    HookJump(0xefde0a,reinterpret_cast<void*>(spatial32::Move));
    for (U n:{0,2,5}) {
        U words[6]{1,2,3,4,5,6};
        U finish=P(words+1+n);
        Check(Call(0x7b1310,{n,P(words)},{P(words+1),finish})==finish);
        for (U item:words) Show(item);
    }
    for (U n:{6,2,3}) {
        source.Point(P(sample),4*n);
        Check(Call(0x7b02a0,{},{P(&dst),P(&source)})==P(&dst));
    }
    U item=7;
    Call(0x7b0ac0,{P(&item)},{P(&dst),dst.end});
    item=8;
    Call(0x7b0ac0,{P(&item)},{P(&dst),dst.start+4});
    for (U it=dst.start;it!=dst.end;it+=4) Show(Word(it));
    Call(0x7b0460,{},{P(&dst)});Check(dst.start==dst.end);
    Call(0x7a78c0,{0,P(&dst)});
}

struct Original {
    unit32::Unit unit;
    U raw[0xb70/4]{0x1381b24},bp[0x100/4]{},manager[0x4c/4]{};
    U m=P(manager),u=unit.Obj(),task=0;
    Rules rules;
    static void Init() {
        cmdbuild32::Register();
        Storage();
        for (U f:{0xb5ea60,0x1068a30,0x107a100,0x1071f70,0x1071f90,0xb661b0}) Call(f);
        taskType=bptest::Describe(0x1548530,0x4c);
        U layer=bptest::Describe(0x154846c,4);
        Check(!Word(layer+20) && !Word(layer+28));
        U value=0,ref[2]{};
        Call(0x6d8790,{},{P(ref),P(&value)});
        Check(ref[0]==P(&value) && ref[1]==layer);
        Check((Call(Slot(layer,5),{0,layer},{P(ref),P("Dynamic")})&255) && value==1);
        Check((Call(Slot(layer,5),{0,layer},{P(ref),P("Default")})&255) && !value);
        U buf[0x4c/4]{};
        Call(0x6da720,{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==taskType);
        Call(0x6da780,{},{P(buf)});
        bptest::ReleaseType(taskType);
        U blank[0x78/4]{};
        Call(0x41f430,{},{P(blank)});blank[0]=Word(layer);
        Call(0x7af4a0,{0,P(blank)});
        Call(0x7af4d0,{0,P(blank)},{0});
        HookJump(0x7a1580,reinterpret_cast<void*>(RefreshUnit));
        HookJump(0x71e470,reinterpret_cast<void*>(Animate));
    }
    static void Finish() {
        for (U f:{0x10a9070,0x10a9010,0x10ae3c0,0x109ea20,0x109ea50}) Call(f);
        cmdbuild32::Finish();
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
        Check(Rollback(Call(0xefe00e,{},{44}))==1);
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x7b0c80);
        Check(vector32::captured);
    }
    explicit Original(const Data& d) : rules(d.mesh) {
        owner=u;animation=P(&animation);
        raw[0x8cc/4]=P(&rules);bp[0x5c/4]=37;
        Word(u+0x1ac)=P(raw);Word(u+0x19c)=P(bp);
        Word(u+0x840)=d.controller?m:0;
        Word(u+0x830)=d.animation?animation:0;
        Check(Call(0x7af5f0,{},{m,u})==m);
        Texts names,categories,input;
        names.Fill({"SET/test","EmptySet"});categories.Fill({"A","B","A"});
        Vector copy;
        Call(0x465f90,{},{P(&copy),P(&names.v)});
        Call(0x7af6d0,{},{m,P(&categories.v),0,copy.start,copy.end,copy.cap});
        Check(Word(m+0x2c)==2);
        U result[2]{};
        Call(0x7b04e0,{P(categories.values)},{m+0x30,P(result)});
        Call(0x7afaa0,{},{m,P(&rules.set),1});
        input.Fill(d.sets);
        task=Call(0x6da540,{0,0,0,0,0,d.noVector?0:P(&input.v)},{d.target?u:0,d.layer,d.clear,d.refresh});
        Check(task && !Word(task+0x1c) && !Word(task+0x20));
        Word(task+0x2c)=0;
    }
    ~Original() {
        Call(0x6da700,{},{task});
        for (U off:{4,20}) Call(0x7a78c0,{0,m+off});
        for (U off:{0x24,0x30}) {
            U head=Word(m+off+4);
            Call(0x7a8630,{0,m+off},{Word(head+4)});
            Call(0xbbc8a0,{},{head});
        }
    }
    U Id(U c) const {
        Check(!c || c==P(&rules.first) || c==P(&rules.second));
        return c==P(&rules.first)?1:c==P(&rules.second)?2:0;
    }
    void Dump() {
        Show(Call(0x7b0180,{0,m}));Show(Id(Call(0x7b0250,{m})));
        for (U off:{4,20}) {
            U begin=Word(m+off+4),end=Word(m+off+8);
            Show((end-begin)/4);
            for (;begin<end;begin+=4) Show(Id(Word(begin)));
        }
    }
    void Run(const Data& d) {
        Show(Call(0x7afcd0,{0,0,0,0,0,P(&rules.empty)},{m})&255);
        Show(Call(0x7afcd0,{0,0,0,0,0,P(&rules.set)},{m})&255);
        Text key;
        for (auto name:{"A","B"}) {
            Assign(key,name);
            Show(Call(0x7afcb0,{m},{P(&key)})&255);
        }
        Check(Call(0x6da380,{0,task})==~0u);
        for (auto name:{"Head","Cape"}) {
            Assign(key,name);
            Show(Id(Call(0x7b0190,{P(&key)},{m})));
        }
        Dump();
        for (U f:{0x7b01d0,0x7b0200}) Show(Call(f,{d.layer,0,P(&rules.second)},{m})&255);
        Call(0x7afbc0,{},{m,P(&rules.set),d.layer});Dump();
    }
    void Save(FILE* file,U n) {
        bvser32::Writer a(file);
        Bind(a,false,u,cmdqueue32::unitType);
        if (n%3==0) a.Write(taskType,reinterpret_cast<void*>(task));
        else if (n%3==1) Call(0x6da170,{},{P(&a),task,0,0});
        else Call(0x6daaf0,{P(&a)},{task});
    }
    void Load(FILE* file,U n,const Data& d) {
        U ref[2]{};
        Call(0x6da680,{},{P(ref)});
        U p=ref[0];
        Check(p && ref[1]==taskType);
        bvser32::Reader a(file);
        Bind(a,true,u,cmdqueue32::unitType);
        if (n%3==0) a.Read(taskType,reinterpret_cast<void*>(p));
        else if (n%3==1) Call(0x6da160,{},{P(&a),p,0,0});
        else Call(0x6daa10,{P(&a)},{p});
        Check(Word(p+0x30)==Word(task+0x30) && !Word(p+0x44));
        U start=Word(p+0x38);
        Check(Word(p+0x3c)-start==d.sets.size()*sizeof(Text));
        for (U i=0;i<d.sets.size();++i) {
            auto& t=reinterpret_cast<Text*>(start)[i];
            Check(std::string(reftest::Data(t),t.size)==d.sets[i]);
        }
        Check((Word(p+0x48)&0xffff)==(d.clear+(d.refresh<<8)));
        Call(0x6da700,{},{p});
    }
};
} // namespace cmdcostume
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdcostume::Cases<cmdcostume::Original>(argc,argv,"cmdcostume32.tmp");
}
