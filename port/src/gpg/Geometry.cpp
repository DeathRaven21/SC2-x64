#include "gpg/Geometry.h"
#include "FloatMath.h"

namespace gpg {

void Quaternion::Normalize(Quaternion& out) const {
    float squared = LengthSquared();
    // COMISS/JB also takes the normalization path on unordered input.
    if (squared >= -1.e-5f && squared <= 1.e-5f) return;
    double inv = 1.0 / std::sqrt(double(squared)); // x87 PC=53
    out = {float(x*inv),float(y*inv),float(z*inv),float(inv*w)};
}

void Sphere::Merge(const Sphere& b) {
    Vector3 diff = b.center-center;
    float squared = diff.Dot(diff);
    float delta = b.radius-radius;
    if (delta*delta >= squared) {
        if (b.radius > radius) *this = b;
        return;
    }
    double distance = std::sqrt(double(squared));
    float r = float((double(radius) + b.radius + distance)*0.5);
    if (distance > 1.e-5f) center = center + diff*((r-radius)/float(distance));
    radius = r;
}

void Sphere::Grow(const Sphere& b) {
    double x = double(b.center.x)-center.x;
    double y = double(b.center.y)-center.y;
    double z = double(b.center.z)-center.z;
    double r = std::sqrt((x*x+z*z)+y*y) + b.radius;
    if (!(radius > r)) radius = float(r);
}

void AxisAlignedBox::Corners(Vector3* out) const {
    float x = LoadX87(low.x), X = LoadX87(high.x);
    for (int i = 0; i < 8; i += 4) {
        float z = i ? high.z : low.z;
        out[i]   = {X,high.y,z};
        out[i+1] = {x,high.y,z};
        out[i+2] = {x,low.y,z};
        out[i+3] = {X,low.y,z};
    }
}

void AxisAlignedBox::Merge(const AxisAlignedBox& b) {
    for (int i = 0; i < 3; ++i) {
        if (!(b.low[i] > low[i])) low[i] = b.low[i];
        if (!(high[i] > b.high[i])) high[i] = b.high[i];
    }
}

void OrientedBox::Corners(Vector3* out) const {
    Vector3 a = axes.Column(0)*extent.x;
    Vector3 b = axes.Column(1)*extent.y;
    Vector3 c = axes.Column(2)*extent.z;
    // The original adds the first axis to the center before the second
    // (0xb84670), even where the decompiler reassociates the sum.
    Vector3 side[] = {b+(a+center), b+(center-a), (center-a)-b, (a+center)-b};
    for (int i = 0; i < 4; ++i) {
        out[i] = side[i]-c;
        out[i+4] = c+side[i];
    }
}

} // namespace gpg
