#include "custom_ai_owners.h"
#include "../customaiindex_fixture.h"
#include "vector_length.h"

namespace customaiindex {
struct Original {
    U number,elements[3]{},requests[3]{};
    Tree first{P(elements),0xc3d9c0,0xc3fbf0,0xc42b80,0xc42be0,0xc42f10,0xc42ef0};
    Tree second{P(requests),0xc3dc20,0xc40080,0xc42c50,0xc42cb0,0xc42f90,0xc42f70};
    explicit Original(U i) : number(i) {
        Check(Call(0xc3c080,{},{P(elements)})==P(elements));
        Check(Call(0xc3c230,{},{P(requests)})==P(requests));
    }
    ~Original() {
        if (number%2) {
            Call(0xc3c150,{P(elements)});
            Call(0xc3c340,{P(requests)});
        } else {
            Call(0xc325e0,{},{P(elements)});
            Call(0xc32640,{},{P(requests)});
        }
        Check(!elements[1] && !requests[1]);
    }
    void Set(U key,const std::string& name,U id,U assign,U hint) {
        S text{};text.capacity=15;customaiowners::Set(P(&text),name);
        if (assign) {
            U a=Call(0xc3c0e0,{P(elements),P(&key)});
            U b=Call(0xc3c290,{0,P(&text)},{P(requests)});
            Value(Field(a));Value(Field(b));
            Field(a)=Field(b)=id;
        } else {
            U pair[]{key,id},other[8]{};
            Check(Call(0xc3e320,{},{P(other),P(&text),P(&id)})==P(other));
            U a=first.Insert(hint%(first.Size()+1),P(pair));
            U b=second.Insert(hint%(second.Size()+1),P(other));
            Value(Field(a+16));Value(Field(b+40));
            Call(0xc3cc00,{},{P(other)});
        }
        stats32::Take(text);
    }
    void Find(U key,const std::string& name) const {
        U a=0,b=0;
        S text{};text.capacity=15;customaiowners::Set(P(&text),name);
        Check(Call(0xc3c1d0,{P(&a),P(elements)},{P(&key)})==P(&a));
        Check(Call(0xc3c3b0,{P(&text),0,0,0,P(requests)},{P(&b)})==P(&b));
        Value(a==first.End()?0:Field(a+16));
        Value(b==second.End()?0:Field(b+40));
        stats32::Take(text);
    }
    void Trace() const {
        Word(first.Size());
        first.Each([](U p){ Word(Field(p+12));Value(Field(p+16)); });
        Word(second.Size());
        second.Each([](U p){ Text(Read(p+12));Value(Field(p+40)); });
    }
    static void Remove(const Tree& tree,U offset,U a,U b) {
        a%=tree.Size()+1;b%=tree.Size()+1;
        if (a>b) std::swap(a,b);
        U it=tree.Erase(a,b);
        Value(it==tree.End()?~0u:Field(it+offset));
    }
    void Erase(U a,U b) { Remove(first,16,a,b);Remove(second,40,a,b); }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        vector32::expectedMessage="map/set<T> too long";
        for (U operation:{0xc3fce0,0xc40170}) {
            U full[]{0,0,operation==0xc3fce0?0x1ffffffeu:0x7fffffeu};
            vector32::captured=false;
            Call(operation,{0,0,0,0,0,P(full)},{0,1,0});
            Check(vector32::captured);
            std::puts(vector32::expectedMessage);
        }
    }
};
} // namespace customaiindex

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc41c90,0xc41d17);
    customaioptions::MapCleanup(0xc41d30,0xc41da8);
    customaioptions::MapCleanup(0xc42170,0xc421f7);
    customaioptions::MapCleanup(0xc42210,0xc42285);
    return customaiindex::Run<customaiindex::Original>(argc,argv);
}