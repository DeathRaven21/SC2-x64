#include "custom_ai_owners.h"
#include "vector_length.h"
#include "../matchrows_fixture.h"

namespace matchrows {
using customaiowners::Read;
struct Original {
    U nodes[6]{},raw[9]{},variant;
    Tree names{P(raw),0xc478a0,0xc48050,0xc49680,0xc496e0,0xc49920,0xc49900};
    Tree selected{P(raw+3),0xc47aa0,0xc484a0,0xc49770,0xc497d0,0xc499f0,0xc499d0};
    Tree backgrounds{P(raw+6),0xc47c60,0xc0c210,0xc49830,0xc0dd60,0xc0daf0,0xc0dad0};
    explicit Original(U i) : variant(i%3) {
        if (variant) {
            Call(variant==1?0xc47860:0xc48110,{0,0,0,0,names.object});
            Call(variant==1?0xc47a60:0xc48560,{0,0,0,0,selected.object});
            Call(0xc0c2d0,{0,0,0,0,backgrounds.object});
        } else {
            Call(0xc474d0,{},{names.object});
            Call(0xc475d0,{},{selected.object});
            Call(0xc0b100,{},{backgrounds.object});
        }
    }
    ~Original() {
        if (variant) {
            Call(0xc0b160,{backgrounds.object});
            Call(variant==1?0xc476a0:0xc47c00,{selected.object});
            Call(variant==1?0xc475a0:0xc47a00,{names.object});
        } else {
            Call(0xc07990,{},{backgrounds.object});
            Call(0xc45250,{},{selected.object});
            Call(0xc451f0,{},{names.object});
        }
        for (auto& m:{names,selected,backgrounds}) Check(!m.End() && !m.Size());
    }
    U Size() const { return names.Size(); }
    U Ptr(U id) { return id?P(nodes+id-1):0; }
    U Index(U p) { return p?(p-P(nodes))/4+1:0; }
    void Put(U id,U p,U q,const std::string& name,U hint,U mode) {
        if (!mode) {
            U a=Call(0xc47530,{names.object,P(&id)});
            U b=Call(0xc47630,{selected.object,P(&id)});
            U c=Call(0xc476d0,{0,P(&id),0,0,0,backgrounds.object});
            Row(id,Index(Word(a)),Index(Word(b)),Read(c));
            Word(a)=Ptr(p);Word(b)=Ptr(q);
            customaiowners::Set(c,name);
        } else {
            U first[]{id,Ptr(p)},second[]{id,Ptr(q)},third[8]{};
            stats32::Text value{};
            value.capacity=15;
            customaiowners::Set(P(&value),name);
            Check(Call(0xc47e50,{0,0,P(&value)},{P(third),P(&id)})==P(third));
            Call(0x4034a0,{0,P(&value)});
            auto insert=[=](Tree map,U key,U pair) {
                if (mode==1) Check(Word(map.Insert(hint,pair)+12)==id);
                else {
                    U out[2]{};
                    Check(Call(key,{map.object},{P(out),pair})==P(out));
                    Check(Word(out[0]+12)==id);
                }
            };
            insert(names,0xc47f90,P(first));
            insert(selected,0xc483e0,P(second));
            insert(backgrounds,0xc487e0,P(third));
            Call(0xc0e1f0,{},{P(third)});
        }
    }
    void Dump() {
        Check(names.Size()==selected.Size() && names.Size()==backgrounds.Size());
        std::vector<U> first,second;
        names.Each([&](U n){ first.push_back(n); });
        selected.Each([&](U n){ second.push_back(n); });
        Check(Call(0xc48310,{names.object})==names.End()+8);
        U previous=selected.End();
        if (selected.Size()) {
            Check(Call(0xc48b10,{0,0,0,0,P(&previous)})==P(&previous));
            Check(previous==second.back());
        }
        U i=0;
        backgrounds.Each([&](U node) {
            U key=Word(node+12),a=first[i],b=second[i];
            Check(key==Word(a+12) && key==Word(b+12));
            Row(key,Index(Word(a+16)),Index(Word(b+16)),Read(node+16));
            ++i;
        });
    }
    void Erase(U begin,U end) {
        for (auto map:{names,selected,backgrounds}) {
            U node=map.Erase(begin,end);
            std::printf(" next%08x",node==map.End()?~0u:Word(node+12));
        }
    }
};
} // namespace matchrows

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc0d0d0,0xc0d157);
    customaioptions::MapCleanup(0xc48f40,0xc48fc7);
    customaioptions::MapCleanup(0xc48fe0,0xc49058);
    customaioptions::MapCleanup(0xc49460,0xc494e7);
    customaioptions::MapCleanup(0xc49500,0xc49578);
    customaioptions::MapCleanup(0xc495b0,0xc49626);
    int result=matchrows::Run<matchrows::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    for (unsigned fn:{0xc48140,0xc48590,0xc488a0}) {
        vector32::captured=false;
        unsigned full[]={0,0,fn==0xc488a0?0x7fffffeu:0x1ffffffeu};
        Call(fn,{0,0,0,0,0,P(full)},{0,1,0});
        matchrows::Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
    return result;
}