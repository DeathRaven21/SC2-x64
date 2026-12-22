#include "army_console.h"
#include "sim_counted.h"
#include "../army_debug_fixture.h"

namespace armydebug {
using bvser32::Word;
struct Tree {
    U graph[9]{},entry[22]{},sentinel[22]{},head[31]{},node[3][31]{};
    U links[3][14]{};
    static void Assign(U p,const char* s) {
        Check(std::strlen(s)<16);
        Word(p+20)=std::strlen(s);Word(p+24)=15;
        std::strcpy(reinterpret_cast<char*>(p+4),s);
    }
    explicit Tree(const Case& c) {
        graph[7]=P(sentinel);graph[8]=1;
        sentinel[0]=sentinel[1]=sentinel[2]=P(entry);sentinel[21]=0x101;
        entry[0]=entry[1]=entry[2]=P(sentinel);entry[21]=1;
        Assign(P(entry)+12,c.Graph());
        entry[10]=0x1362c90;entry[12]=P(head);entry[13]=3;
        Assign(P(entry)+56,"test");
        head[0]=P(node[0]);head[1]=P(node[1]);head[2]=P(node[2]);head[30]=0x101;
        for (U i=0;i<3;++i) {
            auto* p=node[i];
            p[0]=p[2]=P(head);p[1]=P(node[1]);p[30]=1;
            Assign(P(p)+12,nodes[i]);
            auto* value=p+10;
            auto poison=anires::sequence%2 ? 0x55555555u:0xaaaaaaaau;
            for (U j=0;j<20;++j) value[j]=poison;
            Check(Call(0x62ac90,{},{P(value)})==P(value));
            Check(value[8]==poison && value[9]==poison && value[10]==poison);
            Assign(P(value)+4,nodes[i]);
            std::memcpy(value+8,&c.pos[i],12);
            value[12]=P(links[i]);value[13]=value[14]=P(links[i]+14);
            Assign(P(links[i]),nodes[(i+1)%3]);
            Assign(P(links[i])+28,c.missingEdge && i==2 ? "x":nodes[(i+2)%3]);
        }
        node[1][0]=P(node[0]);node[1][2]=P(node[2]);node[1][1]=P(head);
    }
};
struct Original {
    U data[0xb70/4]{},army[0x274/4]{0x137c9bc},brain[0xdc/4]{};
    U s=P(data),a=P(army),b=P(brain);
    armyconsole32::Slots vars{s};
    Tree tree;
    U heights[3]{},map[6]{};
    explicit Original(const Case& c) : tree(c) {
        vars[3]=c.rect;vars[5]=c.type;
        heights[0]=P(c.heights.data());heights[1]=c.w+1;heights[2]=c.h+1;
        map[0]=P(heights);map[2]=c.x;map[3]=c.z;map[4]=c.w;map[5]=c.h;
        Word(s+0x8d0)=P(map);Word(s+0x8f4)=P(tree.graph);
        Word(s+0xb18)=c.focus ? 1:0;
        Word(a+8)=1;Word(a+0x194)=c.hidden;Word(a+0x268)=s;
        Word(b+0xcc)=s;Word(b+0x34)=a;
        Word(b+0x88)=P(c.data.data());Word(b+0x8c)=Word(b+0x88)+12*c.data.size();
    }
    void Playable() { Call(0x80e720,{},{a}); }
    void Attack() { Call(0x62dec0,{},{b}); }
    void Graph() { Call(0x630040,{0,b}); }
    void Copy(U n) {
        U graph[11]{},nodes[3]{};
        Check(Call(0x630380,{0,0,0,0,0,P(tree.entry+10)},{P(graph)})==P(graph));
        Check(graph[3]==3 && graph[2]!=P(tree.head));
        for (int i=0;i<12;++i) {
            char name[]{char((n&1?'d'+i:'o'-i)),0};
            U text[7]{};
            Tree::Assign(P(text),name);
            auto value=Call(0x6317b0,{0,P(text)},{P(graph+1)});
            Check(value && !Word(value+0x18) && !Word(value+0x30) && !Word(value+0x3c));
            for (U j=0;j<3;++j) Word(value+0x20+4*j)=floats::Bits(float(i)+j);
            Check(Call(0x6317b0,{0,P(text)},{P(graph+1)})==value);
        }
        auto* from=reinterpret_cast<U*>(Word(graph[2])+0x28);
        from[8]=from[9]=from[10]=from[15]=from[17]=from[18]=0x7f812345u;
        Check(Call(0x6318b0,{},{P(nodes),P(graph+1)})==P(nodes));
        Call(0x6303f0,{P(graph)});
        Check(!graph[2] && !graph[3]);
        auto head=nodes[1],it=Word(head);
        Check(nodes[2]==15);
        for (U i:{8,9,10,15,17,18}) Check(Word(it+0x28+i*4)==0x7fc12345u);
        Check(Call(0x635f20,{Word(head+4)})==it && Call(0x635f00,{Word(head+4)})==Word(head+8));
        for (U i=0;i<15;++i) {
            Check(it!=head);
            floats::Print(Word(it+0x48));
            Call(0x636030,{0,0,P(&it)});
        }
        Check(it==head);
        for (U i=0;i<15;++i) {
            Call(0x6376c0,{0,0,P(&it)});
            Check(it!=head);
            floats::Print(Word(it+0x50));
        }
        Check(it==Word(head));
        Call(0x633810,{P(nodes)});
        Check(!nodes[1] && !nodes[2]);
    }
    void Dump(bool missing) {
        auto q=Word(s+0x9bc);
        if (!q) { std::puts("-");return; }
        Check(Call(0x879430,{0,s})==q);
        auto count=Word(s+0x9c0);
        Check(Word(count+4)==1 && Word(count+8)==1 && Word(count+12)==q);
        Check(!Call(bvser32::Slot(count,3),{0,count},{0}));
        U n=(Word(q+8)-Word(q+4))/32;
        std::printf("%u ",n);
        for (U i=0;i<n;++i) {
            auto p=Word(q+4)+32*i;
            if (missing && i>=23) {
                floats::Print(Word(p+24));floats::Print(Word(p+28));
            } else floats::Print(*reinterpret_cast<U(*)[8]>(p));
        }
        Word(q+8)=Word(q+4);
        std::puts("");
    }
    ~Original() {
        auto q=Call(0xefe00e,{},{80});
        Check(q && Call(0x8794a0,{},{q})==q);
        Call(0x885ca0,{q,0,0,0,0,s+0x9bc});
        Check(Word(s+0x9bc)==q);
        armyconsole32::FreeCanvas(s);
        Call(0x88dde0,{Call(0x8794a0,{},{Call(0xefe00e,{},{80})})});
        U canvas=Call(0x8794a0,{},{Call(0xefe00e,{},{80})});
        Check(Call(0x88e900,{canvas})==canvas);
    }
};
} // namespace armydebug
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    simcount32::CheckNull(0x88d620,0x1381af8,0x88d6e0,0x88d640,0x88d660,0x88d730);
    return armydebug::Cases<armydebug::Original>(argc,argv);
}
