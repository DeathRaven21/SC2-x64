#include "GroundDecalMesh.h"
#include "GroundDecalVertex.h"
#include "../gpg/FloatMath.h"
#include "DecalBuffer.h"
#include "GeometreeCollision.h"
#include "gpg/Str.h"
#include "gpg/Hash.h"
#include "gpg/Float16.h"
#include "gpg/MatrixMultiply.h"
#include "ViewMatrix.h"
#include <d3dx9.h>
#include <cmath>
#include <cstring>
#include <limits>
#include <tuple>
#include <map>

namespace Moho::draw {
namespace {
using gpg::Vector3;

unsigned TextureKey(const std::string& name) {
    if (name.empty()) return 0;
    auto text=gpg::STR_ToLower(name.c_str());
    return gpg::HashBytes(text.data(),unsigned(text.size()));
}

Box3f Volume(const SDecalInfo& info) {                                         // 0x9cf3f0
    D3DXMATRIX x,y,z,zx,m;
    D3DXMatrixRotationZ(&z,-info.mRotation.z);
    D3DXMatrixRotationX(&x,-info.mRotation.x);
    D3DXMatrixMultiply(&zx,&z,&x);
    D3DXMatrixRotationY(&y,-info.mRotation.y);
    D3DXMatrixMultiply(&m,&zx,&y);
    Box3f box{};
    for (int i=0;i<3;++i) box.axis[i]={m.m[i][0],m.m[i][1],m.m[i][2]};
    box.extent=info.mSize*.5f;
    box.center=info.mPosition+box.axis[0]*box.extent.x+box.axis[2]*box.extent.z;
    return box;
}

gpg::Matrix4 Projection(const Box3f& box) {
    const auto eye=box.center+box.axis[1]*box.extent.y;
    const auto view=ViewMatrix(eye,box.center,box.axis[2]);
    const auto e=box.extent;
    const gpg::Matrix4 ortho{{{2.f/(e.x+e.x),0,0,0},{0,2.f/(e.z+e.z),0,0},
                              {0,0,1.f/(-2.f*e.y),0},{-0.f,-0.f,-0.f,1}}};
    const gpg::Matrix4 scale{{{-.5f,0,0,0},{0,.5f,0,0},{0,0,1,0},{.5f,.5f,0,1}}};
    return gpg::gal::MultiplyMatrices(gpg::gal::MultiplyMatrices(view,ortho),scale);
}

Vector3 Unpack(unsigned word) {
    auto get=[](unsigned v) {
        int bits=v&1023;
        return (bits>512 ? bits-1024 : bits)*(1.f/511.f);
    };
    return {get(word),get(word>>10),get(word>>20)};
}

void TangentFrame(const Box3f& box,const TerrainVertex& v,float* out) {
    auto t=Unpack(v.tangent),b=Unpack(v.binormal),n=Unpack(v.normal);
    D3DXMATRIX terrain(t.x,b.x,n.x,0,t.y,b.y,n.y,0,t.z,b.z,n.z,0,0,0,0,1);
    Normalize(n);
    auto bitangent=Cross(n,box.axis[0]);
    Normalize(bitangent);
    auto tangent=Cross(bitangent,n);
    D3DXMATRIX local(tangent.x,tangent.y,tangent.z,0,
                     bitangent.x,bitangent.y,bitangent.z,0,
                     n.x,n.y,n.z,0,0,0,0,1);
    D3DXMATRIX m;
    D3DXMatrixMultiply(&m,&local,&terrain);
    for (unsigned i=0;i<3;++i)
        std::memcpy(out+i*3,m.m[i],3*sizeof(float));
}

void Pack(std::uint16_t* out,const float* v) {                                  // 0x9cefd0
    for (int i=0;i<4;++i) out[i]=gpg::gal::FloatToHalf(v[i]);
}
} // namespace

bool GroundDecalKey::operator<(const GroundDecalKey& b) const {
    return std::tie(order,diffuse,normal)<std::tie(b.order,b.diffuse,b.normal);
}

bool GroundDecalMesh::Project(const SDecalInfo& info,const TerrainMesh& mesh) {
    return Project(info,mesh.Vertices(),mesh.Chunks());
}

bool GroundDecalMesh::Project(const SDecalInfo& info,const std::vector<TerrainVertex>& source,
                              const std::vector<TerrainMesh::Chunk>& chunks) { // 0x9d0150
    indices.clear();
    vertices.clear();
    key={info.mSortOrder,TextureKey(info.mTextures[0]),TextureKey(info.mTextures[1])};
    box=Volume(info);
    std::vector<unsigned> hits;
    hits.reserve(128);
    unsigned low=~0u,high=0;
    for (const auto& chunk:chunks) CollectTriangles(chunk.tree,box,hits,low,high);
    if (hits.empty()) return false;
    auto matrix=Projection(box);
    const float expires=info.mExpires ? float(double(info.mExpires)*.1f)
                                      : std::numeric_limits<float>::max();
    indices.reserve(hits.size());
    ProjectedDecalVertices projected;
    ReserveDecalVertices(projected,hits.size()/3);
    std::map<unsigned,std::uint16_t> remap;
    for (auto index:hits) {
        if (index>=source.size()) {
            indices.clear();
            return false;
        }
        // The remap stores only a word. The original keeps appending
        // vertices past 65,535 even when the index wraps back to zero.
        auto [entry,fresh]=remap.emplace(index,std::uint16_t(projected.size()));
        indices.push_back(entry->second);
        if (!fresh) continue;
        const auto& v=source[index];
        auto uv=ProjectPoint(matrix,v.position);
        ProjectedDecalVertex vertex{v.position,{uv.x,uv.y,uv.z},{},{}};
        if (key.normal) TangentFrame(box,v,vertex.frame);
        AppendDecalVertex(projected,vertex);
    }
    vertices.reserve(projected.size()*Stride());
    for (const auto& v:projected) {
        const auto& p=v.position;
        const auto& uv=v.coordinates;
        float packed[12]={uv.x,uv.y,uv.z,1};
        NormalVertex vertex{{{gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)},expires,{}},{}};
        if (key.normal) {
            std::memcpy(packed+3,v.frame,sizeof(v.frame));
            Pack(vertex.frame,packed+4);
            Pack(vertex.frame+4,packed+8);
        }
        Pack(vertex.base.packed,packed);
        auto* first=reinterpret_cast<const std::uint8_t*>(&vertex);
        vertices.insert(vertices.end(),first,first+Stride());
    }
    return true;
}
} // namespace Moho::draw
