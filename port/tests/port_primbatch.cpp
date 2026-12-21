#include "../src/moho/PrimitiveBatch.h"
#include "prim_batch_fixture.h"

using namespace geometry;
using Vertex=Moho::TextureVertex;
using Matrix=gpg::Matrix4;
struct Session : Moho::PrimitiveBatch {
    explicit Session(bool) {}
    void UVs(Moho::TextureUV b,Moho::TextureUV s) { mBias=b; mScale=s; }
    void Draw(unsigned mode,const Vertex* p) {
        switch (mode) {
        case 0: DrawQuad(p[0],p[1],p[2],p[3]); break;
        case 1: DrawTriangle(p[0],p[1],p[2]); break;
        case 2: DrawLine(p[0],p[1]); break;
        case 3: DrawPoint(*p); break;
        case 4: DrawQuad(p[0].position,p[1].position,p[2].position,p[3].position,p->color); break;
        case 5: PushVertex(*p); break;
        }
    }
    void Bulk(unsigned mode,const Vertex* p,U vertices,const Index* indices,U count) {
        if (indices) DrawIndexed(Primitive(mode),p,vertices,indices,count);
        else PrimitiveBatch::Draw(Primitive(mode),p,count);
    }
    void Matrices(unsigned mode,const Matrix& a,const Matrix& b) {
        if (mode==0) SetView(a);
        if (mode==1) SetProjection(b);
        if (mode==2) SetTransforms(a,b);
    }
    void Submit() override {
        Trace(mTopology,mVertices.data(),unsigned(mVertices.size()),mIndices.data(),
              unsigned(mIndices.size()),&mView,&mProjection,mTransformsChanged);
    }
    void Finish() { if (Empty()) Submit(); else Flush(); }
};

#include "primbatch_script.inc"
int main(int argc,char** argv) {
    Session guarded(true);
    Vertex source{{1,2,3},0,{0,0}};
    Index invalid[]{0,1,0};
    guarded.Bulk(2,&source,1,invalid,1);
    if (!guarded.Empty() || !guarded.Indices().empty()) return 3;
    return Exercise(argc>1?std::atoi(argv[1]):3000);
}
