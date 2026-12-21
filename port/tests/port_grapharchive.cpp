#include "grapharchive_native.h"

namespace grapharchive {
struct Native {
    RType *nodes,*trees;
    Native() {
        GRAPH_RegisterArchive();
        GRAPH_RegisterArchive();
        SER_RunHelpers();
        bptest::Describe<STreeNode>();
        bptest::Describe<SGraphTree>();
        bptest::Describe<SGraphManager>();
        nodes=bptest::Describe<NodeMap>();
        trees=bptest::Describe<GraphMap>();
    }
    template<class A> void Transfer(A& a,SGraphManager g,Data d) {
        using archive_fields::Field;
        Field(a,g);
        if (!d.Active()) return;
        auto& tree=g.mTrees.at(d.Name());
        auto& node=tree.mNodes.at("A");
        node.mPrevious=&node;
        node.mFlag4C=true;
        node.mValue44=d.Distance();
        node.mValue48=d.Penalty();
        Field(a,node);
        Check(node.mPrevious==&node && node.mFlag4C && node.mValue44==d.Distance() && node.mValue48==d.Penalty());
        Field(a,tree.mNodes);
        Field(a,tree);
        Field(a,g.mTrees);
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        GraphMap data;
        float distance=0;
        SGraphManager g{data,distance};
        for (U i=0;i<n;++i) {
            Fill(g,{i});
            Transfer(a,g,{i});
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        GraphMap data;
        float distance=0;
        SGraphManager g{data,distance};
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Transfer(a,g,{i});
            Verify(g,{i});
            bptest::Lexical(trees,&data);
            if (!data.empty()) {
                bptest::Lexical(nodes,&data.begin()->second.mNodes);
                SGraphTree copy;
                copy.mNodes=data.begin()->second.mNodes;
                Check(copy.mNodes.size()==3);
                copy.mNodes.clear();
                Check(copy.mNodes.empty());
            }
        }
    }
};
} // namespace grapharchive

int main(int argc,char** argv) {
    return anires::Run<grapharchive::Native>(argc>1?std::atoi(argv[1]):512,"grapharchive64.tmp");
}
