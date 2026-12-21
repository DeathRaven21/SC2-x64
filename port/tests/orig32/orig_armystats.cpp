#include "entity_category.h"
#include "../armystats_fixture.h"

namespace armytest {
using bvser32::Word;
using stats32::Node;
struct Original {
    U data[8]{},p=P(data);
    Original() {
        Check(Call(0x811880,{0,0,0,0,p})==p);
        Check(Call(0x811920,{0,0,0,0,p+0x14})==p+0x14);
        Check(data[1] && data[6]);
    }
    ~Original() {
        Call(0x811950,{p+0x14});
        Call(0x63da00,{0,data[1]},{1});
    }
    Node* Root() { return reinterpret_cast<Node*>(data[1]); }
    Node* Raw(const char* name) { return reinterpret_cast<Node*>(Call(0x64f9a0,{},{p,P(name),0})); }
    Node* Apply(const char* name,U op,int n,float f) {
        U key=P(name);
        switch (op) {
            case 0: return reinterpret_cast<Node*>(Call(0x64e090,{0,p},{key}));
            case 1: return reinterpret_cast<Node*>(Call(0x64e0a0,{0,p},{key}));
            case 2: return reinterpret_cast<Node*>(Call(0x64fbe0,{0,p},{key}));
            case 3: return reinterpret_cast<Node*>(Call(0x64fd20,{0,p},{key}));
            case 4: return reinterpret_cast<Node*>(Call(0x8223f0,{},{p,key}));
            case 5: Call(0x64e0b0,{0,p,0,0,0,P(&n)},{key}); break;
            case 6: Call(0x64e0f0,{0,p,0,0,0,P(&f)},{key}); break;
            case 7: Call(0x64e130,{0,p},{key,P(&n)}); break;
            case 8: Call(0x64e160,{0,p,0,0,P(&f)},{key}); break;
            case 9: Call(0x64e190,{0,p},{key,P(&n)}); break;
            case 10: Call(0x64e1e0,{0,p},{key,P(&f)}); break;
            case 11: {
                U item=Call(0x64fac0,{},{p,key});
                Call(0x651930,{0,0,item,0,P(&f)});
                break;
            }
        }
        return Raw(name);
    }
    Values Read(Node* node) {
        Check(P(node->vt)==0x1364628);
        return {node->mType,node->mMode,U(node->mValue)};
    }
    void Mode(Node* node,int mode) { Call(0x41b360,{0,0,P(node),0,U(mode)}); }
    void Print(Node* node) {
        auto v=Read(node);
        std::printf("[%s %d %d %08x",node->mName.c_str(),v.type,v.mode,v.bits);
        for (auto* i=node->FirstChild();i;i=i->NextSibling()) Print(i);
        std::printf("]");
    }
    void ByBlueprint(Node* item,U cycle) {
        blueprint32::Blueprint bp[entries]{};
        category32::Category category{};
        category.Init();
        U map=P(item)+0xa8,head=Word(map+4),result=0;
        for (U i=0;i<entries;++i) {
            U j=(i*13)%entries;
            bp[j].ordinal=int(j+7);
            if ((j+cycle)%3) category.Add(j+7);
            U pair[]{P(&bp[j]),floats::Bits(float(j)*.75f)};
            Call(0x826b20,{map,0,0,0,P(&result)},{head,P(pair)});
            Check(Word(result+12)==pair[0] && Word(result+16)==pair[1]);
        }
        auto sample=[&] { floats::Print(CallSSE(0x822110,{P(item)},{P(&category)})); };
        sample();
        category.helper=p;
        sample();
        for (U i=0;i<entries/2;++i) {
            U n=(i*7+cycle)%Word(map+8),it=Word(head);
            for (U k=0;k<n;++k) Call(0x64dc40,{0,0,P(&it)});
            U next=it;
            Call(0x64dc40,{0,0,P(&next)});
            Check(Call(0x64cf20,{0,0,0,0,map,P(&result)},{it,next})==P(&result) && result==next);
            sample();
        }
        Check(Call(0x64d010,{Word(head+4)})==Word(head));
        Check(Call(0x64cff0,{Word(head+4)})==Word(head+8));
        Call(0x64cf20,{0,0,0,0,map,P(&result)},{Word(head),head});
        Check(result==head && !Word(map+8));
        sample();
        category.Reset();
    }
    void Validate() {
        U copy[3]{};
        Check(Call(0x64c820,{},{P(copy),p+0x14})==P(copy));
        Check(copy[1]!=data[6] && copy[2]==data[7]);
        Check(Call(0x64dd80,{Word(copy[1]+4)})==Word(copy[1]));
        Check(Call(0x64dd60,{Word(copy[1]+4)})==Word(copy[1]+8));
        U node=Word(copy[1]),original=Word(data[6]);
        for (U i=0;i<copy[2];++i) {
            Check(node!=original && Word(node+0x28)==Word(original+0x28));
            auto* key=reinterpret_cast<stats32::Text*>(node+12);
            Check(!std::strcmp(key->c_str(),reinterpret_cast<stats32::Text*>(original+12)->c_str()));
            U result[2]{0,1};
            Check(Call(0x650660,{},{P(copy),P(result),node+12})==P(result) && result[0]==node && !result[1]);
            stats32::Text name{};
            Call(0x4058a0,{0,P(&name)},{P(key->c_str())});
            Check(!std::strcmp(name.c_str(),key->c_str()));
            Call(0x64f800,{0,0,0,0,P(&name)});
            Check(name.capacity==15 && !name.size);
            Call(0x64de50,{0,0,P(&node)});
            Call(0x64de50,{0,0,P(&original)});
        }
        Check(node==copy[1] && original==data[6]);
        Call(0x811950,{P(copy)});
        for (U op:{0x63da20,0x64c610,0x64ca80}) {
            U m[3]{},it=0;
            Call(op==0x63da20 ? 0x64ca10 : 0x64ca50,{0,0,0,0,P(m)});
            Call(0x64ca40,{P(&it),P(m)});
            Check(it && m[1]==it && Word(it+4)==it);
            Call(op,{P(m)});
            Check(!m[1] && !m[2]);
        }
        Check(!data[2] && !data[3]);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return armytest::Run<armytest::Original>(argc,argv);
}
