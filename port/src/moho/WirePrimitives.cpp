#include "WirePrimitives.h"
#include "gpg/fastvector.h"

namespace Moho::draw {
namespace {
using Vec=gpg::Vector3;
using Index=std::uint16_t;
constexpr auto lines=PrimitiveBatch::Primitive::Lines;
constexpr float tenthTurn=0.6283185482025146484375f;                             // 0x13b69e8
constexpr float latitudeStep=0.28559935092926025390625f;                         // 0x13b69f8

template<class T>
void Append(gpg::fastvector<T>& list,const T& value) {
    if (list.mEnd==list.mCapacity)
        list.InsertRange(list.mEnd,&value,&value+1); // 0x45d7e0 vertices, 0x45d990 indices
    else
        *list.mEnd++=value;
}

void Axis(PrimitiveBatch& batch,Vec origin,Vec direction,std::uint32_t color) {
    batch.DrawLine({origin,color,{0,0}},{origin+direction,color,{1,0}});
}
}

void DrawWireEllipse(PrimitiveBatch& batch,Vec center,Vec x,Vec y) {
    gpg::fastvector_n<TextureVertex,25> vertices;
    gpg::fastvector_n<Index,48> indices;
    constexpr std::uint32_t green=0xff00ff00;
    for (Index i=0;i<10;++i) {
        double angle=double(i)*tenthTurn;
        auto sine=Sine(angle);
        Vec offset{float(y.x*sine),float(y.y*sine),float(y.z*sine)};
        Vec p=center+x*float(Cosine(angle))+offset;
        Append(vertices,TextureVertex{p,green,{.5f,.5f}});
        Append(indices,i);
        Append(indices,Index(i+1));
    }
    Append(vertices,TextureVertex{vertices[0].position,green,{1,0}});
    batch.DrawIndexed(lines,vertices.begin(),unsigned(vertices.size()),indices.begin(),10);
}

void DrawWireCircle(PrimitiveBatch& batch,Vec center,Vec normal,float radius) {
    auto q=Rotation::Between({0,0,1},normal,{1,0,0});
    DrawWireEllipse(batch,center,q.Rotate({radius,0,0}),q.Rotate({0,radius,0}));
}

void DrawWireSphere(PrimitiveBatch& batch,Vec center,float radius) {
    auto x=IdentityRotation.Rotate({1,0,0});
    auto y=IdentityRotation.Rotate({0,1,0});
    auto z=IdentityRotation.Rotate({0,0,1});
    for (int i=0;i<5;++i) {
        double angle=double(i)*tenthTurn;
        DrawWireCircle(batch,center,x*float(Cosine(angle))+y*float(Sine(angle)),radius);
    }
    for (int i=1;i<=10;++i) {
        double angle=double(i)*latitudeStep;
        auto p=center+z*float(Cosine(angle)*radius);
        DrawWireCircle(batch,p,z,float(Sine(angle)*radius));
    }
}

void DrawAxes(PrimitiveBatch& batch,Vec center,const Rotation& q,float length) {
    Axis(batch,center,q.Rotate({length,0,0}),0xffff0000);
    Axis(batch,center,q.Rotate({0,length,0}),0xff00ff00);
    Axis(batch,center,q.Rotate({0,0,length}),0xff0000ff);
}

void DrawAxes(PrimitiveBatch& batch,const gpg::Matrix4& matrix,float length) {
    auto row=[&](int i) { return Vec{matrix.row[i][0],matrix.row[i][1],matrix.row[i][2]}; };
    Axis(batch,row(3),row(0)*length,0xffff0000);
    Axis(batch,row(3),row(1)*length,0xff00ff00);
    Axis(batch,row(3),row(2)*length,0xff0000ff);
}

void DrawWireBox(PrimitiveBatch& batch,const DebugDraw::Box& box,std::uint32_t color) {
    static constexpr Index indices[]{0,1,2,3,4,5,6,7,0,2,1,3,4,6,5,7,0,4,1,5,2,6,3,7};
    auto x=box.axes[0]*box.extent.x,y=box.axes[1]*box.extent.y,z=box.axes[2]*box.extent.z;
    TextureVertex vertices[8];
    for (int i=0;i<8;++i) {
        auto p=i&4 ? box.center+x : box.center-x;
        p=i&2 ? p+y : p-y;
        p=i&1 ? p+z : p-z;
        vertices[i]={p,color,{0,0}};
    }
    batch.DrawIndexed(lines,vertices,8,indices,12);
}

void DrawWireQuad(PrimitiveBatch& batch,Vec origin,Vec x,Vec y,std::uint32_t color) {
    static constexpr Index indices[]{0,1,1,2,2,3,3,0};
    Vec b=origin+x;
    TextureVertex vertices[]{
        {origin,color,{0,0}},{b,color,{1,0}},{y+b,color,{1,1}},{y+origin,color,{0,1}}
    };
    batch.DrawIndexed(lines,vertices,4,indices,4);
}

} // namespace Moho::draw
