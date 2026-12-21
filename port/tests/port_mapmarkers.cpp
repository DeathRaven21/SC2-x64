#include "../src/moho/AiMarker.h"
#include "../src/moho/Disk.h"
#include "../src/moho/Sim.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
#include "mapmarkers_fixture.h"

namespace mapmarkers {
using namespace Moho;
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* info) override { Require(!info);return Virtual(name); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Native {
    Sim sim;
    Reader input;
    Native() {
        DISK_SetFileSystem(std::make_unique<Files>());
        for (unsigned invalid:{1,2,3,4}) {
            Generate(2,invalid);
            auto empty=AiMarkerUtility::Load(sim,source,&input);
            Require(empty->mTrees.empty() && empty->mMarkers.size()==11);
            for (auto& slot:empty->mMarkers) Require(slot.second.empty());
        }
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Sample(Digest& out) {
        auto g=AiMarkerUtility::Load(sim,source,&input);
        Require(g->mSim==&sim && g->mMarkers.size()==11);
        out.Word(Bits(g->mGraphDistance));
        for (auto& [type,list]:g->mMarkers) {
            out.List(type,U(list.size()));
            for (auto& marker:list) {
                auto v=marker.mPosition;
                out.Position(v.x,v.y,v.z);out.Name(marker.mName.c_str());
            }
        }
        for (auto& [graph,tree]:g->mTrees) {
            ++out.graphs;
            out.Name(graph.c_str());out.Name(tree.mName.c_str());
            for (auto& [name,node]:tree.mNodes) {
                ++out.nodes;
                out.Name(name.c_str());out.Name(node.mName.c_str());
                auto v=node.mPosition;
                out.Position(v.x,v.y,v.z);
                out.Word(Bits(node.mValue3C));out.Word(U(node.mPrevious!=nullptr));
                out.Word(Bits(node.mValue44));out.Word(Bits(node.mValue48));out.Word(node.mFlag4C);
                out.Word(U(node.mAdjacent.size()));
                for (auto& edge:node.mAdjacent) {
                    ++out.edges;
                    out.Name(edge.c_str());
                }
                auto before=node.mAdjacent.size();
                node.mAdjacent.push_back(node.mName);
                Require(node.mAdjacent.size()==before+1 && node.mAdjacent.back()==name);
            }
        }
    }
};
} // namespace mapmarkers
int main(int argc,char** argv) { return mapmarkers::Run<mapmarkers::Native>(argc,argv); }
