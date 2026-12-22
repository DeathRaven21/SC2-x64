#include "../src/moho/GraphList.h"
#include "../src/moho/UICommandGraph.h"
#include "../src/moho/MeshInstance.h"
#include "../src/moho/ScmFactory.h"
#include "meshlods_fixture.h"
#include "graphlist_fixture.h"

namespace graphlist {
using namespace Moho;
struct Tables {
    GraphList<int,float> widths;
    GraphList<UserCommand*,CommandWaypoint> points;
    GraphList<std::pair<CommandWaypoint*,CommandWaypoint*>,CommandEdge> edges;
};
struct Native {
    static inline std::shared_ptr<RScmResource> model;
    draw::MeshRenderer renderer;
    std::shared_ptr<draw::MeshInstance> ghost;
    UserCommand command{SSTICommandConstantData{},false,3};
    CommandEdge links[4];
    CommandWaypoint anchors[2];
    Tables src,dst;
    static void Setup() {
        SCM_RegisterReflection();
        meshlods::GenerateModel(0);
        model=RScmResource::Create("trial.scm",
            gpg::CopyMemBuffer(scmtest::file.data(),unsigned(scmtest::file.size())));
        Check(bool(model));
    }
    void Start(bool active) {
        renderer.Tree().Resize(128,128);
        auto* raw=active?renderer.Create(5,0xff808080u,{1,1,1},false,10,model).release():nullptr;
        ghost.reset(raw);
        Check(bool(ghost)==active && ghost.use_count()==1);
        Check(!std::get_deleter<int>(ghost));
    }
    void Probe(Sample s) {
        auto* before=command.mWeakHead;
        auto owners=ghost.use_count();
        {
            std::pair<UserCommand*,CommandWaypoint> entry{};
            auto& node=entry.second;
            if (s.Command()) node.command.Set(&command);
            if (s.Ghost()) node.ghost=ghost;
            for (U k=0;k<2;++k) {
                auto& edges=k?node.outgoing:node.incoming;
                edges.resize(s.Edges(k),nullptr);
                for (U i=0;i<edges.size();++i) edges[i]=links+i%4;
            }
            node.incoming.ResetStorage();
            Check(node.incoming.mStart==node.incoming.mOriginal && !node.incoming.size() &&
                  node.incoming.capacity()==1);
        }
        Check(command.mWeakHead==before && ghost.use_count()==owners);
    }
    void Add(Sample s) {
        Probe(s);
        auto f=[&](U index) { return floats::FromBits(s.Bits(index)); };
        src.widths.emplace_back(int(s.seed),f(0));
        auto* a=anchors+(s.seed&1);
        auto* b=anchors+((s.seed>>1)&1);
        auto& e=src.edges.emplace_back(std::make_pair(a,b),CommandEdge{}).second;
        e.count=int(s.seed);e.width=f(1);e.source=b;e.dest=a;
        e.output=f(2);e.input=f(3);e.highlighted=s.seed&1;
        auto& p=src.points.emplace_back(s.seed%2?&command:nullptr,CommandWaypoint{}).second;
        p.id=s.seed;
        if (s.Command()) p.command.Set(&command);
        if (s.Ghost()) p.ghost=ghost;
        p.position={f(0),f(1),f(2)};p.weight=f(3);
        p.dragging=s.seed&1;p.terminal=s.seed&2;p.valid=s.seed&4;
        p.tangent={f(4),f(5),f(6)};p.source={f(7),f(8),f(9)};
        p.size=f(10);p.arrival=s.Bits(11);
        for (U k=0;k<2;++k) {
            auto& list=k?p.outgoing:p.incoming;
            list.resize(s.Edges(k),nullptr);
            for (U j=0;j<list.size();++j) if (U id=s.Link(k,j)) list[j]=links+id-1;
        }
    }
    void Insert(U at,U first,U last) {
        auto add=[=](auto& dest,const auto& source) {
            InsertGraphRange(dest,std::next(dest.begin(),at),std::next(source.begin(),first),
                             std::next(source.begin(),last));
        };
        add(dst.widths,src.widths);add(dst.edges,src.edges);add(dst.points,src.points);
    }
    void Trace() {
        Print(U(dst.points.size()));
        for (auto& [k,v]:dst.widths) { Print(k);Print(v); }
        for (auto& [k,e]:dst.edges) {
            Print(U(k.first-anchors));Print(U(k.second-anchors));
            Print(e.count);Print(e.width);Print(U(e.source-anchors));Print(U(e.dest-anchors));
            Print(e.output);Print(e.input);Print(U(e.highlighted));
        }
        for (auto& [key,p]:dst.points) {
            Print(U(key==&command));Print(p.id);Print(U(p.command.Get()==&command));
            Print(p.position);Print(p.weight);
            Print(U(p.dragging)|(U(p.terminal)<<8)|(U(p.valid)<<16));
            Print(U(bool(p.ghost)));Print(U(p.ghost.use_count()));
            Print(p.tangent);Print(p.source);Print(p.size);Print(p.arrival);
            for (auto* list : {&p.incoming,&p.outgoing}) {
                if (list->size()>2) list->EraseRange(list->begin()+1,list->begin()+2);
                Print(U(list->size()));Print(U(list->capacity()));
                for (auto* ptr:*list) Print(ptr?U(ptr-links+1):0);
                list->ResetStorage();
                Check(list->empty() && list->capacity()==1 && list->begin()==list->mOriginal);
            }
        }
        for (auto& [key,p]:src.points)
            Check(p.incoming.size()==Sample{p.id}.Edges(0) && p.outgoing.size()==Sample{p.id}.Edges(1));
        Owners();
    }
    void Owners() {
        Print(U(ghost.use_count()));
        U count=0;
        for (auto* link=command.mWeakHead;link;link=link->mNext) {
            Check(link->mOwner==&command.mWeakHead);
            unsigned id=0;
            bool seen=false;
            for (auto* t:{&src,&dst}) for (auto& [k,p]:t->points) {
                if (link==&p.command) { Print(id);seen=true; }
                ++id;
            }
            Check(seen && ++count<=id);
        }
        Print(count);
    }
    void Clear() {
        for (auto* t:{&src,&dst}) {
            t->points.clear();t->edges.clear();t->widths.clear();
            Owners();
        }
        Check(ghost.use_count()==1 && !command.mWeakHead);
        std::weak_ptr<draw::MeshInstance> weak=ghost;
        Print(U(!renderer.Empty()));
        ghost.reset();
        Check(weak.expired() && renderer.Empty());
    }
    static void Limits() {
        auto limit=[](auto* p,U n) {
            using V=std::remove_pointer_t<decltype(p)>;
            CheckGraphListSize<V>(n-1);
            try { CheckGraphListSize<V>(n); std::abort(); }
            catch (const std::length_error& ex) { Check(std::string(ex.what())=="list<T> too long"); }
        };
        limit((float*)nullptr,0x1fffffffu);
        limit((CommandWaypoint*)nullptr,0x1ffffffu);
        limit((CommandEdge*)nullptr,0x71c71c7u);
        model.reset();
    }
};
} // namespace graphlist
int main(int argc,char** argv) {
    return graphlist::Run<graphlist::Native>(argc,argv);
}