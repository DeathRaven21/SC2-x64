#pragma once
#include "DrawBounds.h"

namespace Moho::draw {
struct BoxContact {
    gpg::Vector3 first,second,normal;
    float depth;
};

struct Projection {
    float low,high;
};

Projection Project(const Box3f&,gpg::Vector3 direction);                       // 0x49d630
bool Separated(const Box3f&,const Box3f&,gpg::Vector3 direction,float& overlap); // 0x49d700
gpg::Vector3 SupportOpposite(const Box3f&,gpg::Vector3 direction);              // 0x49d3d0
bool Contact(const Box3f&,const Box3f&,BoxContact&);                           // 0x49c910
} // namespace Moho::draw
