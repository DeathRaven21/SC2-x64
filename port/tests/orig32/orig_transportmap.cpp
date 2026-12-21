#include "bvser.h"
#include "spatial_entities.h"
#include "vector_unwind.h"
#include "../transportmap_fixture.h"

namespace transportmap {
using bvser32::Word;

// The insert operation copies both the string and the vector.
struct Value {
    U fields[11]{};
    explicit Value(const std::string& key) {
        fields[5]=key.size();
        fields[6]=std::max(15u,fields[5]);
        if (fields[5]>15) fields[1]=P(key.c_str());
        else std::memcpy(fields+1,key.c_str(),fields[5]+1);
    }
};
struct Original {
    U tree[3]{};
    static void Setup() {
        bvser32::Redirect();
        spatial32::Prepare();
        vector32::Cleanup(0x6aa960,{0x6aa9db});
    }
    Original() { Call(0x6aa840,{0,0,0,0,P(tree)}); }
    ~Original() { Call(0x6a6d40,{P(tree)}); }
    static std::string Key(U p) {
        U s=Word(p+0x24)<16 ? p+0x10:Word(p+0x10);
        return {reinterpret_cast<const char*>(s),Word(p+0x20)};
    }
    void Add(const std::string& name,const Item* items,U size) {
        Value v(name);
        v.fields[8]=P(items);
        v.fields[9]=v.fields[10]=P(items+size);
        U result[2]{};
        Check(Call(0x6a8250,{},{P(tree),P(result),P(&v)})==P(result));
        Print(result[1]&255);
        Check(Key(result[0])==name);
    }
    void Dump() const {
        U root=tree[1],n=tree[2],p=Word(root);
        if (n) {
            Check(Call(0x6ab630,{Word(root+4)})==p);
            Check(Call(0x6ab610,{Word(root+4)})==Word(root+8));
        }
        Print(n);
        for (U i=0;i<n;++i) {
            Check(p!=root);
            Name(Key(p));
            U a=Word(p+0x2c),b=Word(p+0x30);
            Check(b-a<=20*12);
            Print((b-a)/20);
            for (;a!=b;a+=20) Print(*reinterpret_cast<const Item*>(a));
            Call(0x6ab500,{0,0,P(&p)});
        }
        Check(p==root);
        for (U i=0;i<n;++i) {
            Call(0x6ab4a0,{0,0,P(&p)});
            Name(Key(p));
        }
        Check(p==Word(root));
    }
    void Output(U p) const {
        if (p==tree[1]) std::printf("- ");
        else Name(Key(p));
    }
    void Find(const std::string& key) const {
        Value v(key);
        Output(Call(0x6aa870,{P(tree),0,0,0,0,P(&v)}));
    }
    U At(U i) const {
        U p=0;
        Call(0x6ab080,{P(&p),Word(tree[1])});
        while (i--) Call(0x6ab500,{0,0,P(&p)});
        return p;
    }
    void Erase(U i) {
        U out=0;
        Check(Call(0x6ab110,{},{P(tree),P(&out),At(i)})==P(&out));
        Output(out);
    }
    void Erase(U i,U j) {
        U out=0;
        Check(Call(0x6aa780,{0,0,0,0,P(tree),P(&out)},{At(i),At(j)})==P(&out));
        Output(out);
    }
};
} // namespace transportmap
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return transportmap::Run<transportmap::Original>(argc,argv);
}
