#pragma once
#include "Geometree.h"
#include "DrawBounds.h"

namespace Moho::draw {

double TriangleArea(float a,float b,float c);                                  // 0x4956c0
bool Intersects(const gpg::AxisAlignedBox&,const gpg::Triangle&,gpg::Vector3 normal); // 0x493250
bool IntersectLine(const gpg::AxisAlignedBox&,gpg::Vector3 origin,
                   gpg::Vector3 inverseDirection,float& t);                    // 0x494c60
bool IntersectLine(const gpg::Triangle&,gpg::Vector3 origin,
                   gpg::Vector3 direction,float& t);                           // 0x494e60
bool IntersectLine(const Geometree&,gpg::Vector3 origin,
                   gpg::Vector3 direction,float& t);                           // 0x4910b0

bool Intersects(const Box3f&,const gpg::Triangle&,gpg::Vector3 normal);          // 0x493a30
bool Overlaps(const gpg::AxisAlignedBox&,const Box3f&);                         // 0x494580
void CollectTriangles(const Geometree&,const Box3f&,std::vector<Geometree::Index>& indices,
                      Geometree::Index& minVertex,Geometree::Index& maxVertex); // 0x490a90

// Geometree mesh positions occupy the first three floats of each vertex.
gpg::Vector3 MeshPosition(const Geometree::Mesh&,Geometree::Index vertex);

} // namespace Moho::draw
