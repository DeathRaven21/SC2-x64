#pragma once
#include "grapharchive_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiGraphArchive.h"
#include "../src/moho/ArchiveFields.h"

namespace grapharchive {
using namespace Moho;
using namespace gpg;
using NodeMap=decltype(SGraphTree::mNodes);
using GraphMap=decltype(AiMarkerUtility::mTrees);

template<class T> inline void Object(T& object) {
    auto ref=object.GetDerivedObjectRef();
    Check(ref.mObj==&object && ref.mType==object.GetClass() && ref.mType==RTYPE_Of<T>());
}
inline void Fill(SGraphManager g,Data d) {
    g.mTrees.clear();
    g.mGraphDistance=d.Distance();
    if (!d.Active()) return;
    auto& tree=g.mTrees[d.Name()];
    tree.mName=d.Name();
    for (U i=0;i<3;++i) {
        auto name=std::string(1,char('A'+i));
        auto& node=tree.mNodes[name];
        node.mName=name;
        auto p=d.Position(i);
        node.mPosition={p.x,p.y,p.z};
        if (i<2) node.mAdjacent.emplace_back(1,char('B'+i));
        if (i==1) node.mValue3C=d.Penalty();
        node.mPrevious=&node;
        node.mFlag4C=true;
    }
}
inline void Verify(SGraphManager g,Data d) {
    Object(g);
    Check(g.mGraphDistance==d.Distance() && g.mTrees.size()==U(d.Active()));
    if (!d.Active()) return;
    auto& tree=g.mTrees.at(d.Name());
    Object(tree);
    Check(tree.mName==d.Name() && tree.mNodes.size()==3);
    for (U i=0;i<3;++i) {
        auto name=std::string(1,char('A'+i));
        auto& node=tree.mNodes.at(name);
        Object(node);
        auto p=d.Position(i);
        Check(node.mName==name && node.mPosition.x==p.x && node.mPosition.y==p.y && node.mPosition.z==p.z);
        Check(node.mValue3C==(i==1?d.Penalty():0) && !node.mPrevious && !node.mFlag4C);
        Check(node.mAdjacent.size()==U(i<2));
        if (i<2) Check(node.mAdjacent.front()==std::string(1,char('B'+i)));
    }
}
} // namespace grapharchive
