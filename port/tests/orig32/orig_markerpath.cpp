#include "influence_map.h"
#include "bvser.h"
#include "statvalues.h"
#include "position_query.h"
#include "spatial_entities.h"
#include "../marker_path_fixture.h"

namespace markerpath {
using influence32::Word;
struct Original : influence32::Map {
    using Text=stats32::Text;
    U heights[3]{0,257,257},terrain[6]{P(heights),0,0,0,256,256},sim[0xb70/4]{};
    U army[0x320/4]{0x137c9bc},armies[1]{};
    U graph[10]{},entry[22]{},sentinel[22]{},head[31]{},node[count][31]{};
    std::vector<Text> links[count];
    static Text Make(const std::string& s) {
        Text t{};
        Require(s.size()<16);
        t.size=s.size();t.capacity=15;
        std::strcpy(t.small,s.c_str());
        return t;
    }
    static void Put(U p,const std::string& s) {
        auto t=Make(s);
        std::memcpy(reinterpret_cast<void*>(p),&t,sizeof t);
    }
    U Tree(U first,U end,U parent) {
        if (first==end) return P(head);
        auto i=first+(end-first)/2;
        U* n=node[i];
        n[0]=Tree(first,i,P(n));n[1]=parent;n[2]=Tree(i+1,end,P(n));
        n[30]=1;
        Put(P(n)+12,Name(i));
        return P(n);
    }
    Original() {
        army[0x268/4]=P(sim);
        sim[0x8d0/4]=P(terrain);
        sim[0x938/4]=P(armies);sim[0x93c/4]=sim[0x940/4]=P(armies+1);
        Call(0xb7f3f0,{P(sim)+0x58});
        for (U i:{0x100,0x120}) Call(0x402ec0,{0,P(army)+i});
        Init(P(sim),P(army));
        graph[7]=P(sentinel);graph[8]=1;
        sentinel[0]=sentinel[1]=sentinel[2]=P(entry);sentinel[21]=0x101;
        entry[0]=entry[1]=entry[2]=P(sentinel);entry[21]=1;
        Put(P(entry)+12,"LandGraph");
        entry[10]=0x1362c90;entry[12]=P(head);entry[13]=count;
        Put(P(entry)+56,"LandGraph");
        head[0]=P(node[0]);head[1]=Tree(0,count,P(head));head[2]=P(node[count-1]);head[30]=0x101;
    }
    ~Original() {
        Reset();
        for (U i:{0x100,0x120}) Call(0x402df0,{0,P(army)+i});
    }
    void Start(float scale) { graph[9]=Bits(scale); }
    void Add(U i,Point p,const std::vector<std::string>& edges,float cost) {
        U* v=node[i]+10;
        std::memset(v,0,80);v[0]=0x1362c70;
        Put(P(v)+4,Name(i));std::memcpy(v+8,&p,12);
        auto& adj=links[i];adj.clear();
        for (auto& edge:edges) adj.push_back(Make(edge));
        v[12]=P(adj.data());v[13]=v[14]=v[12]+28*adj.size();
        v[15]=Bits(cost);
    }
    void Order(const markerpath::Query& q,const std::vector<Point>& points,bool heap) {
        U brain[0xf8/4]{};
        brain[0xcc/4]=P(sim);
        sim[0x8f4/4]=P(graph);
        query32::Query query(P(brain));
        query.Set(points);
        U first=query.storage[5],last=query.storage[6];
        Text name{};
        stats32::Init(name,q.graph.c_str());
        Regs r{};
        // Each of these two original entry points owns the by-value name.
        if (!heap) {
            U args[8]{P(&q.start)};
            std::memcpy(args+1,&name,sizeof name);
            r.ecx=query.p;
            call_orig(0x8562a0,&r,args,8);
        } else {
            U comp[16]{},args[10]{P(comp),P(&q.start),P(graph)+20};
            std::memcpy(args+3,&name,sizeof name);
            call_orig(0x855d90,&r,args,10);
            Require(r.eax==P(comp));
            U sort[19]{first,last,0};
            Require(Call(0x8563f0,{0,0,0,0,0,P(comp)},{P(sort+3)})==P(sort+3));
            Call(0x8563a0,{0,0,0,0,P(comp)});
            r={};
            call_orig(0x85a700,&r,sort,19);
        }
        for (U p=first;p<last;p+=12) std::printf(" %u",U(reinterpret_cast<Point*>(p)->y));
        for (auto& item:node) std::printf(" %d/%x",int(item[29]&255),item[27]);
        sim[0x8f4/4]=0;
    }
    void Run(const markerpath::Query& q) {
        U obj=P(graph)+20;
        Text graphName=Make(q.graph),from=Make(q.from),to=Make(q.to),first{},toward{};
        bool found=Call(0x912e70,{0,0,0,0,0,obj},{P(&graphName)})&255;
        Call(0x9126d0,{},{obj,P(&first),P(&graphName),P(&q.start)});
        Call(0x9127f0,{0,0,0,0,0,P(&q.start)},{obj,P(&toward),P(&graphName),P(&q.goal)});
        std::printf("%d %s %s ",int(found),first.c_str(),toward.c_str());
        Call(0x4034a0,{0,P(&first)});Call(0x4034a0,{0,P(&toward)});
        float distance=-1;
        Point data[count]={{1,2,3},{4,5,6}};
        U path[4]={0,P(data),P(data+2),P(data+count)};
        U influence=q.withThreat?Value():0;
        if (q.byName)
            Call(0x912a80,{},{obj,P(&graphName),P(path),P(&distance),P(&from),P(&to),influence,U(q.type)});
        else Call(0x9129c0,{0,P(&graphName),0,0,0,obj},{P(path),P(&distance),P(&q.start),P(&q.goal),influence});
        Require(path[1]==P(data));
        influence::Show(Bits(distance));influence::Show((path[2]-path[1])/12);
        for (U i=0;i<(path[2]-path[1])/12;++i) Show(data[i]);
        for (auto& item:node) {
            auto* v=item+10;
            std::printf("%d/%s ",int(v[19]),v[16]?reinterpret_cast<Text*>(v[16]+4)->c_str():"");
            influence::Show(v[17]);influence::Show(v[18]);
        }
    }
};
} // namespace markerpath
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    spatial32::Prepare();
    Call(0x107e6d0);Call(0x107e6b0);
    return markerpath::Cases<markerpath::Original>(argc>1?std::atoi(argv[1]):512);
}
