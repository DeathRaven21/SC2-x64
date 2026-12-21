#include "AiGraphArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "MathReflect.h"
#include "gpg/RMapType.h"
#include "gpg/RVectorType.h"

namespace Moho {
using namespace gpg;
namespace {
using archive_fields::Field;
using archive_fields::Value;

inline void Text(ReadArchive& a,std::string& s) { a.ReadString(&s); }
inline void Text(WriteArchive& a,std::string& s) { a.WriteString(s); }

template<class A> void Node(A* a,void* p,int,RRef*) {                          // 0x919280, 0x919320
    auto& node=*static_cast<STreeNode*>(p);
    Text(*a,node.mName);
    Field(*a,node.mPosition);
    Field(*a,node.mAdjacent);
    Value(*a,node.mValue3C);
    // The route search owns the predecessor, scores and visited flag.
}

template<class A> void Tree(A* a,void* p,int,RRef*) {                          // 0x9193c0, 0x919420
    auto& tree=*static_cast<SGraphTree*>(p);
    Field(*a,tree.mNodes);
    Text(*a,tree.mName);
}

template<class A> void Manager(A* a,void* p,int,RRef*) {                       // 0x919480, 0x9194e0
    auto& manager=*static_cast<SGraphManager*>(p);
    Field(*a,manager.mTrees);
    Value(*a,manager.mGraphDistance);
}
} // namespace

RType* STreeNode::GetClass() const { return RTYPE_Of<STreeNode>(); }
RRef STreeNode::GetDerivedObjectRef() { return {this,GetClass()}; }
RType* SGraphTree::GetClass() const { return RTYPE_Of<SGraphTree>(); }
RRef SGraphTree::GetDerivedObjectRef() { return {this,GetClass()}; }
RType* SGraphManager::GetClass() const { return RTYPE_Of<SGraphManager>(); }
RRef SGraphManager::GetDerivedObjectRef() { return {this,GetClass()}; }

void GRAPH_RegisterArchive() {
    MATH_RegisterReflection();
    RTYPE_RegisterStringVector();
    static BlueprintType<STreeNode> node("STreeNode",".?AUSTreeNode@Moho@@",nullptr);
    static SerSaveLoadHelper<STreeNode> nodeFields(Node<ReadArchive>,Node<WriteArchive>);
    static BlueprintType<SGraphTree> tree("SGraphTree",".?AUSGraphTree@Moho@@",nullptr);
    static SerSaveLoadHelper<SGraphTree> treeFields(Tree<ReadArchive>,Tree<WriteArchive>);
    static BlueprintType<SGraphManager> graph("SGraphManager",".?AUSGraphManager@Moho@@",nullptr);
    static SerSaveLoadHelper<SGraphManager> graphFields(Manager<ReadArchive>,Manager<WriteArchive>);
    static RMapType<std::string,STreeNode> nodes(                             // 0x91a0a0
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@USTreeNode@Moho@@"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@V?$allocator@U?$pair@"
        "$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@USTreeNode@Moho@@@std@@@2@@"
        "std@@");
    static RMapType<std::string,SGraphTree> trees(                            // 0x91a100
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@USGraphTree@Moho@@"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@V?$allocator@U?$pair@"
        "$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@USGraphTree@Moho@@@std@@@2@@"
        "std@@");
}
} // namespace Moho
