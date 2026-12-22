#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../meshcache_fixture.h"

namespace meshcache {
using bvser32::Word;
struct Shared { U ptr=0,control=0; };
struct Key {
    U data[5]{};
    Key(U blueprint,Shared material,bool animated) {
        if (material.control) ++Word(material.control+4);
        Check(Call(0x9d9c00,{blueprint,0,0,0,P(data)},
                   {material.ptr,material.control,U(animated)})==P(data));
    }
    Key(const Key& key) { Check(Call(0x9e1900,{P(data),P(key.data)})==P(data)); }
    ~Key() {
        if (trial&1) Call(0x9d9c70,{0,P(data)});
        else Check(Call(0x9d9cd0,{0,P(data)},{0})==P(data));
    }
};
struct Original {
    U index[3]{},blueprints[8][40]{},objects[4]{},controls[4][3]{};
    Shared materials[4]{},models[Count]{};
    static void Setup() {
        bvser32::Redirect();
        vector32::Cleanup(0x9e9e60,{0x9e9eda});
        auto block=Call(0x9e6c90);
        Check(block);
        Call(0xbbc8a0,{},{block});
    }
    static void Finish() {
        U map[]{0,0,0x9249248};
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        vector32::expectedMessage="map/set<T> too long";
        Call(0x9e7ee0,{0,0,0,0,0,P(map)});
        Check(vector32::captured);
    }
    Original() {
        Check(Call(0x9e1550,{0,0,0,0,P(index)})==P(index));
        for (U i=1;i<4;++i) {
            controls[i][1]=controls[i][2]=1;
            materials[i]={P(objects+i),P(controls[i])};
        }
    }
    ~Original() {
        Check(!index[2]);
        // A failed control-block allocation must remove the just-inserted
        // placeholder. Exercise its cleanup entry and normal map teardown.
        for (U i=0;i<8;++i) {
            Key key=Make(7*i);
            U pair[7]{},result[2]{};
            std::copy_n(key.data,5,pair);
            for (U pass=0;pass<2;++pass) {
                Check(Call(0x9e7c50,{0,0,0,0,P(pair)},{P(index),P(result)})==P(result));
                Check(result[0] && result[1]==1-pass);
            }
            if (!i) {
                U erase[]{P(index),result[0]};
                Call(0x9ea230,{P(erase)});
            }
            Check(index[2]==i);
        }
        Call(trial&1?0x9e15a0:0x9e4210,{P(index)});
        Check(!index[1] && !index[2]);
        for (U i=1;i<4;++i) Check(controls[i][1]==1);
    }
    Key Make(U i) {
        Id id(i);
        return Key(P(blueprints[id.blueprint]),materials[id.material],id.animated);
    }
    void Compare(U i,U j) {
        Key a=Make(i),second=Make(j),b(second);
        Shared material{a.data[2],a.data[3]},copy;
        Check(Call(0x9d9d30,{P(&copy),P(&material)})==P(&copy));
        Check(copy.ptr==material.ptr && copy.control==material.control);
        Call(0x9e3fa0,{P(&copy)});
        Check(!copy.ptr && !copy.control);
        Check((Call(0x9d9cb0,{0,0,P(b.data),0,P(a.data)})&255)==U(i<j));
    }
    void Fetch(U i,Shared& out,bool create) {
        Id id(i);
        Key key=Make(i);
        U bp=key.data[1];
        auto* input=key.data;
        if (input[3]) ++Word(input[3]+4);
        U result=create?
            Call(0x9e6f40,{0,P(materials+id.material),P(index)},
                 {P(&out),input[0],input[1],input[2],input[3],input[4],P(&bp)}):
            Call(0x9e7a20,{0,P(index)},{P(&out),input[0],input[1],input[2],input[3],input[4]});
        Check(result==P(&out));
    }
    void Get(U i) {
        Shared found;
        Fetch(i,found,false);
        Check(found.ptr==models[i].ptr);
        Shared value;
        Fetch(i,value,true);
        Check(value.ptr && Word(value.ptr+0x20)==P(blueprints[Id(i).blueprint]));
        Check(Word(value.ptr+0x30)==Word(value.ptr+0x34));
        Check(Call(0x9ea380,{0,value.control},{0x156d5a0})==value.control+16);
        Shared copy;
        U old=Word(value.control+8);
        Check(Call(0x9e7ea0,{P(&copy),P(&value)})==P(&copy));
        Check(Word(value.control+8)==old+1);
        Call(0x9e79a0,{P(&copy)});
        Check(Word(value.control+8)==old);
        Check(!Call(0x9ea380,{0,value.control},{0x153b4b4}));
        if (models[i].ptr) {
            Check(value.ptr==models[i].ptr);
            Call(0x9e0570,{P(&value)});
        } else models[i]=value;
        Call(0x9e0570,{P(&found)});
    }
    void Drop(U i) {
        Check(Word(models[i].control+4)==1);
        Call(0x9e0570,{P(models+i)});
        models[i]={};
        Shared out;
        Fetch(i,out,false);
        Check(!out.ptr && !out.control);
    }
    void Refresh(U i) {
        U p=models[i].ptr;
        Call(0x9dfe70,{0,p},{P("asset.scm")});
        Check(!Call(0x9df950,{0,0,p}) && Word(p+0x20)==P(blueprints[Id(i).blueprint]));
    }
    void Snapshot() {
        std::printf(" %u:%u,%u,%u",index[2],controls[1][1],controls[2][1],controls[3][1]);
    }
};
} // namespace meshcache

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshcache::Run<meshcache::Original>(argc,argv);
}
