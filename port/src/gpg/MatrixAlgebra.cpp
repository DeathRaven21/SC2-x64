#include "gpg/Geometry.h"
#include <cmath>

namespace gpg {
namespace {
Vector3 Cross(Vector3 a, Vector3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
}

Matrix3 Matrix3::Orthonormalized() const { // 0xb8f3c0
    Vector3 x{}; // defined temporary even when the first column cannot be normalized
    Column(0).Normalize(x);
    Vector3 z = Cross(x,Column(1));
    z.Normalize(z);
    Vector3 y = Cross(z,x);
    y.Normalize(y);
    return FromColumns(x,y,z);
}

void Matrix3::Orthonormalize() { // 0xb8ec10
    *this = Orthonormalized();
}

bool Matrix3::IsIdentity(float tolerance) const { // 0xb8f9f0
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            float diff = row[i][j]-(i == j ? 1.f : 0.f);
            if (!(diff >= -tolerance && tolerance >= diff)) return false;
        }
    return true;
}

bool Matrix3::IsOrthonormal(float tolerance) const { // 0xb8f7b0
    Matrix3 transpose;
    Transpose(transpose);
    Matrix3 product = *this*transpose;
    for (int i = 0; i < 3; ++i) {
        auto v = Column(i);
        double squared = double(v.z)*v.z + double(v.y)*v.y + double(v.x)*v.x;
        double error = std::sqrt(squared)-1.;
        // The first lower bound and all three upper bounds use a float spill.
        if (!((i == 0 ? double(float(error)) : error) >= -tolerance && tolerance >= float(error)))
            return false;
    }
    if (!product.IsIdentity(tolerance)) return false;
    auto perpendicular = [&](int i, int j) {
        float dot = Column(i).DotReverse(Column(j));
        return dot >= -tolerance && tolerance >= dot;
    };
    return perpendicular(1,0) && perpendicular(2,0) && perpendicular(2,1);
}

void Matrix3::Inverse(Matrix3& out) const { // 0xb8f540
    // Write in the original order. An aliased destination changes the input
    // of subsequent cofactors. The singular fallback at 0x18cad5c is zero.
    const auto& a = row[0];
    const auto& b = row[1];
    const auto& c = row[2];
    auto& x = out.row[0];
    auto& y = out.row[1];
    auto& z = out.row[2];
    x.x = b.y*c.z-b.z*c.y;
    y.x = c.x*b.z-b.x*c.z;
    z.x = b.x*c.y-c.x*b.y;
    float det = x.x*a.x + y.x*a.y + a.z*z.x;
    if (det >= -1.e-5f && det <= 1.e-5f) {
        out = {};
        return;
    }
    x.y = a.z*c.y-c.z*a.y;
    x.z = b.z*a.y-a.z*b.y;
    y.y = a.x*c.z-c.x*a.z;
    y.z = b.x*a.z-b.z*a.x;
    z.y = c.x*a.y-a.x*c.y;
    z.z = b.y*a.x-b.x*a.y;
    out *= 1.f/det;
}

Matrix3 Matrix3::operator-() const { // 0xb8f730
    Matrix3 out;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) out.row[i][j] = -row[i][j];
    return out;
}

Matrix3 Matrix3::operator+(const Matrix3& b) const { // 0xb8faf0
    return {{row[0]+b.row[0], row[1]+b.row[1], row[2]+b.row[2]}};
}

Matrix3 Matrix3::operator-(const Matrix3& b) const { // 0xb8fb80
    return {{row[0]-b.row[0], row[1]-b.row[1], row[2]-b.row[2]}};
}

// 0xb8fc10. This variant writes to the output as it goes and adds in a
// different order from 0xb853a0, even with non-overlapping arguments.
void Matrix3::MultiplyTo(const Matrix3& b, Matrix3& out) const {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            auto a = row[i], c = b.Column(j);
            float x = a.x*c.x, y = a.y*c.y, z = a.z*c.z;
            switch (3*i+j) {
            case 0: case 3: case 5: out.row[i][j] = x+z+y; break;
            case 1: case 8: out.row[i][j] = y+z+x; break;
            default: out.row[i][j] = x+y+z; break;
            }
        }
    }
}

Matrix3 Matrix3::operator*(float factor) const { // 0xb8fda0, 0xb8edf0
    Matrix3 out = *this;
    out *= factor;
    return out;
}

Matrix3 Matrix3::operator/(float divisor) const { // 0xb8fe20
    return *this*(1.f/divisor);
}

} // namespace gpg
