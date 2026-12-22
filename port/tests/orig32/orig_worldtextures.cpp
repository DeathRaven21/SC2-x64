#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "ref_view.h"
#include "../worldtextures_fixture.h"

namespace worldtextures {
struct Control { U* ops; U refs,weak,id; };
struct Ref { Control* sheet; Control* control; };
struct Pair { stats32::Text key,value; };
static_assert(sizeof(Pair)==56);
static U device[15],pool[11],*resources=pool,ops[4];
static Control controls[64];
static U __thiscall Resources(void*) { return P(&resources); }
static void __thiscall Dispose(Control* item) {
    Check(!item->refs && item->weak && live);
    --live;
}
static void __thiscall Destroy(Control* item) { Check(!item->refs && !item->weak); }
static Ref* __thiscall Load(void*,Ref* out,const char* path,U watcher,U fallback) {
    Check(!watcher && (fallback&255));
    U id=Request(path);
    Check(id<64);
    if (id) {
        auto* item=controls+id;
        Check(!item->refs && !item->weak);
        *item={ops,1,1,id};
        *out={item,item};
    } else *out={};
    return out;
}
template<class F> static U Address(F f) { return P(reinterpret_cast<void*>(f)); }
struct Original {
    U self=Call(0xa970c0);
    stats32::Vector<Pair> names{};
    Ref pin{};
    static void Prepare() {
        bvser32::Redirect();
        bvser32::Word(0x18f9760)=P(device);
        *reinterpret_cast<unsigned char*>(0x1937314)=1;
        device[14]=Address(Resources);
        pool[10]=Address(Load);
        ops[1]=Address(Dispose);
        ops[2]=Address(Destroy);
        U table[3]{};
        Call(0xa98340,{0,0,0,0,P(table)});
        for (U i=0;i<31;++i) {
            struct Entry { reftest::Text key,path; Ref ref{}; } entry;
            auto key=Name(i%17),path=Path(i);
            entry.key.assign(key.data(),key.size());
            entry.path.assign(path.data(),path.size());
            U inserted[2]{};
            Check(Call(0xa98180,{},{P(table),P(inserted),P(&entry)})==P(inserted));
            Check((inserted[1]&255)==U(i<17));
            auto& value=*reinterpret_cast<stats32::Text*>(inserted[0]+40);
            Check(std::string(value.c_str(),value.size)==Path(i%17));
        }
        U first=0,end=0,last=0;
        Call(0xa97290,{P(&first),P(table)});
        Call(0xa972a0,{P(&end),P(table)});
        Call(0xa972b0,{P(&last),P(table)});
        Check(end==last && last==table[1]);
        U root=bvser32::Word(Call(0xa97cb0,{P(table)}));
        Check(first==Call(0xa97c80,{root}));
        Call(0xa98cc0,{0,0,P(&last)});
        Check(last==Call(0xa97c60,{root}) && last==bvser32::Word(Call(0xa97ca0,{P(table)})));
        U it=first;
        for (U i=0;i<8;++i) Call(0xa98750,{0,0,P(&it)});
        U after=0;
        Check(Call(0xa98280,{0,0,0,0,P(table),P(&after)},{it,last})==P(&after));
        Check(after==last && table[2]==9);
        Call(0xa975a0,{P(table)});
        Check(!table[2]);
        Call(0xa97260,{P(table)});
        Check(!table[1] && !table[2]);
        vector32::Cleanup(0xa98be0,{0xa98c5b});
        vector32::Cleanup(0xa987d0,{0xa989a7,0xa98a92});
        vector32::Cleanup(0xa993d0,{0xa99428});
        vector32::Cleanup(0xa996a0,{0xa99735});
    }
    static void Release(Ref& ref) {
        if (ref.control) Call(0x429250,{0,P(ref.control)});
        ref={};
    }
    ~Original() {
        Release(pin);
        Call(0xa97870,{P(&names)});
        if (names.begin) Call(0xbbc8a0,{},{P(names.begin)});
        Call(0xa96f00,{0,self},{1});
    }
    void Set(const std::string& key,const std::string& path) {
        reftest::Text k,t;
        k.assign(key.data(),key.size());
        t.assign(path.data(),path.size());
        Call(0xa95170,{0,self},{P(&k),P(&t)});
    }
    void Remove(const std::string& key) {
        reftest::Text k;
        k.assign(key.data(),key.size());
        Call(0xa95260,{0,self},{P(&k)});
    }
    void Get(const std::string& key,bool keep) {
        reftest::Text k;
        k.assign(key.data(),key.size());
        Ref result{};
        Check(Call(0xa952a0,{0,self},{P(&result),P(&k)})==P(&result));
        Check(result.sheet==result.control);
        Result(result.sheet?result.sheet->id:0,result.control?result.control->refs:0);
        if (keep) { Release(pin); pin=result; }
        else Release(result);
    }
    void Trace() {
        Call(0xa95360,{0,self},{P(&names)});
        Result((P(names.end)-P(names.begin))/56,(P(names.cap)-P(names.begin))/56);
        for (auto* p=names.begin;p!=names.end;++p) {
            Text(std::string(p->key.c_str(),p->key.size));
            Text(std::string(p->value.c_str(),p->value.size));
        }
    }
    void Clear() { Call(0xa954a0,{0,self}); }
    static void Limit() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa98d30);
        Check(vector32::captured);
        vector32::captured=false;
        vector32::expectedMessage="map/set<T> too long";
        U map[]{0,0,0x03fffffe};
        Call(0xa98370,{0,0,0,0,0,P(map)},{0,0,0,0});
        Check(vector32::captured);
    }
};
} // namespace worldtextures
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return worldtextures::Run<worldtextures::Original>(argc,argv);
}
