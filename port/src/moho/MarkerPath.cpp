#include "AiMarker.h"
#include "InfluenceMap.h"
#include "SimVectorCount.h"
#include "gpg/Sort.h"
#include <cmath>

namespace Moho {
namespace {
float DistanceSquared(const gpg::Vector3& a,const gpg::Vector3& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}
std::string Closest(const SGraphTree& tree,const gpg::Vector3& point,const gpg::Vector3* goal) {
    float best=-1;
    std::string result;
    for (auto& item:tree.mNodes) {
        auto& node=item.second;
        float distance=DistanceSquared(node.mPosition,point);
        if ((best<0 || best>distance) && (!goal || DistanceSquared(point,*goal)>DistanceSquared(node.mPosition,*goal))) {
            best=distance;
            result=node.mName;
        }
    }
    return result;
}
} // namespace

bool AiMarkerUtility::HasGraph(const std::string& graph) const {
    return mTrees.find(graph)!=mTrees.end();
}

std::string AiMarkerUtility::NearestNode(const std::string& graph,const gpg::Vector3& point) const {
    auto it=mTrees.find(graph);
    return it==mTrees.end() ? std::string{}:Closest(it->second,point,nullptr);
}

std::string AiMarkerUtility::NearestNodeToward(const std::string& graph,const gpg::Vector3& point,
                                               const gpg::Vector3& goal) const {
    auto it=mTrees.find(graph);
    if (it==mTrees.end()) return {};
    auto name=Closest(it->second,point,&goal);
    return name.empty()?NearestNode(graph,point):name;
}

void AiMarkerUtility::FindPath(const std::string& graph,std::vector<gpg::Vector3>& path,float& distance,
                               const gpg::Vector3& from,const gpg::Vector3& to,const CInfluenceMap* influence) const {
    auto last=NearestNode(graph,to);
    auto first=NearestNode(graph,from);
    FindPath(graph,path,distance,first,last,influence,THREATTYPE_AntiSurface);
}

void AiMarkerUtility::FindPath(const std::string& graph,std::vector<gpg::Vector3>& path,float& distance,
                               const std::string& from,const std::string& to,
                               const CInfluenceMap* influence,EThreatType type) const {
    FindPath(graph,path,distance,from,to,influence,type,mGraphDistance);
}

void AiMarkerUtility::FindPath(const std::string& graph,std::vector<gpg::Vector3>& path,float& distance,
                               const std::string& from,const std::string& to,
                               const CInfluenceMap* influence,EThreatType type,float weight) const {
    distance=0;
    auto it=mTrees.find(graph);
    if (it==mTrees.end()) return;
    auto& nodes=it->second.mNodes;
    auto a=nodes.find(from),b=nodes.find(to);
    if (a==nodes.end() || b==nodes.end()) return;
    for (auto& item:nodes) {
        auto& node=item.second;
        node.mPrevious=nullptr;
        node.mValue44=node.mValue48=0;
        node.mFlag4C=false;
    }
    auto* start=&a->second;
    auto* last=&b->second;
    auto* current=start;
    std::vector<const STreeNode*> open;
    start->mFlag4C=true;
    while (current!=last) {
        for (const auto& edge:current->mAdjacent) {
            auto next=nodes.find(edge);
            if (next==nodes.end() || next->second.mFlag4C) continue;
            auto& child=next->second;
            child.mPrevious=current;
            auto& p=current->mPosition;
            auto& q=child.mPosition;
            child.mValue44=float(std::sqrt(double(DistanceSquared(q,p)))+child.mValue3C+current->mValue44);
            if (influence && weight>0) {
                float threat=float(influence->ThreatBetween(p,q,true,type,-1))*weight;
                if (threat>0) child.mValue44+=threat;
            }
            child.mValue48=float(std::sqrt(double(DistanceSquared(q,last->mPosition)))+child.mValue44);
            // Each node is visited at discovery. Pending nodes keep their first predecessor.
            child.mFlag4C=true;
            if (open.size()==open.capacity())
                open.reserve(SimVectorAppendCapacity<4>(open.size()));       // 0x917920
            open.push_back(&child);
        }
        gpg::Sort(open.begin(),open.end(),[](const STreeNode* lhs,const STreeNode* rhs) {
            return lhs->mValue48>rhs->mValue48;
        });
        if (open.empty()) return; // No route leaves the caller's old path intact.
        current=open.back();
        open.pop_back();
    }
    std::size_t n=0;
    for (auto* node=last;node!=start;node=node->mPrevious) ++n;
    path.resize(SimVectorCount<12>(n));
    for (auto* node=last;node!=start;node=node->mPrevious) {
        // 0x912e10 adds each cumulative cost again while walking backwards.
        distance+=node->mValue44;
        path[--n]=node->mPosition;
    }
}
} // namespace Moho
