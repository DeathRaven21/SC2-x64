#include "GeometreeCache.h"
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <stdexcept>

namespace Moho::draw {

void GeometreeCache::Vertex::UpdateScore() {
    float cache=0;
    if (slot>=0) {
        if (slot<3) cache=.75f;
        else cache=float(std::pow(1.-double(slot-3)*(1.f/29.f),1.5));
    }
    double valence=std::pow(double(live),-.5);
    score=float(valence+valence+cache);
}

void GeometreeCache::Append(const gpg::Vector3* positions,size_t count,const std::vector<Index>& indices,
                            std::vector<Index>& output) {
    if (indices.size()%3) throw std::invalid_argument("Geometree triangle index count");
    struct Face {
        std::array<Index,3> corners;
        bool emitted=false;
        float score=0;
        std::array<Index,3> records;
    };
    std::vector<Face> faces(indices.size()/3);
    for (size_t i=0;i<faces.size();++i) {
        auto& f=faces[i];
        for (int j=0;j<3;++j) {
            Index v=indices[i*3+j];
            if (!positions || v>=count) throw std::out_of_range("Geometree position");
            auto it=std::find_if(vertices.begin(),vertices.end(),
                [&](const Vertex& r) { return r.source==positions+v; });
            f.corners[j]=v;
            f.records[j]=Index(it-vertices.begin());
            if (it==vertices.end()) {
                vertices.emplace_back();
                it=vertices.end()-1;
                it->source=positions+v;
            }
            ++it->live;
            it->triangles.push_back(Index(i));
        }
    }
    for (auto& r:vertices) {
        if (r.live) r.UpdateScore();
        else r.score=-1;
    }
    // Initial and refreshed triangle scores add the corners in distinct
    // orders. The resulting rounding affects strict comparisons below.
    for (auto& f:faces) {
        auto [a,b,c]=f.records;
        f.score=vertices[a].score+vertices[c].score+vertices[b].score;
    }
    for (size_t i=0;i<faces.size();++i) {
        float highest=-FLT_MAX;
        Index best=0;
        for (size_t j=0;j<faces.size();++j) {
            auto& f=faces[j];
            if (!f.emitted && f.score>highest) {
                highest=f.score;
                best=Index(j);
            }
        }
        auto& f=faces[best];
        output.insert(output.end(),f.corners.begin(),f.corners.end());
        f.emitted=true;
        for (auto index:f.records) {
            auto prev=std::find(recent.begin(),recent.end(),index);
            if (prev!=recent.end()) recent.erase(prev);
            recent.push_back(index);
            auto& v=vertices[index];
            --v.live;
            auto face=std::find(v.triangles.begin(),v.triangles.end(),best);
            if (face!=v.triangles.end()) v.triangles.erase(face);
        }

        std::vector<Index> changed;
        int slot=0;
        for (auto it=recent.rbegin();it!=recent.rend();++it,++slot) {
            auto& v=vertices[*it];
            v.slot=slot<32 ? slot : -1;
            if (!v.live) continue;
            v.UpdateScore();
            changed.insert(changed.end(),v.triangles.begin(),v.triangles.end());
        }
        if (recent.size()>32) recent.erase(recent.begin(),recent.end()-32);
        for (auto index:changed) {
            auto& update=faces[index];
            auto [a,b,c]=update.records;
            update.score=vertices[c].score+vertices[b].score+vertices[a].score;
        }
    }
}

} // namespace Moho::draw
