#include "gpg/Geometry.h"
#include "FloatMath.h"
#include <limits>

namespace gpg {

void SinCos(float angle, float& sine, float& cosine) { // 0xb8e7d0
    // FSINCOS leaves the input on the stack without pushing a second value
    // when range reduction fails. Recreate the masked empty-stack result
    // without actually underflowing the caller's x87 stack.
    if (std::isfinite(angle) && std::abs(angle) >= 0x1p63f) {
        cosine = angle;
        sine = -std::numeric_limits<float>::quiet_NaN();
        return;
    }
    __asm__ volatile("flds %2\n\tfsincos\n\tfstps %1\n\tfstps %0"
                     : "=m"(sine), "=m"(cosine) : "m"(angle) : "st", "st(1)");
}

void Vector3::Normalize(Vector3& out) const { // 0xb8e890
    float squared = Dot(*this);
    if (squared >= -1.e-5f && squared <= 1.e-5f) return;
    double factor = 1./std::sqrt(double(squared));
    out = {float(x*factor),float(y*factor),float(z*factor)};
}

float Vector3::DotReverse(Vector3 b) const { // 0xb8e940
    return z*b.z + y*b.y + x*b.x;
}

Matrix3 Matrix3::FromColumns(Vector3 a, Vector3 b, Vector3 c) { // 0xb8e970
    Matrix3 m;
    for (int i = 0; i < 3; ++i)
        m.row[i] = {LoadX87(a[i]),LoadX87(b[i]),LoadX87(c[i])};
    return m;
}

Matrix3 Matrix3::Diagonal(Vector3 d) { // 0xb8eae0
    return {{{d.x,0,0},{0,d.y,0},{0,0,d.z}}};
}

Matrix3& Matrix3::operator*=(float factor) { // 0xb8eb70
    for (auto& v : row) v *= factor;
    return *this;
}

Matrix3 Matrix3::FromAxisAngle(Vector3 a, float angle) { // 0xb8ec40
    float s,c;
    SinCos(angle,s,c);
    auto diag = [=](float f) {
        float squared = f*f;
        return (1.f-squared)*c+squared;
    };
    float xy = (1.f-c)*a.y*a.x, xz = (1.f-c)*a.z*a.x, yz = (1.f-c)*a.z*a.y;
    return {{{diag(a.x),xy-a.z*s,a.y*s+xz},
             {a.z*s+xy,diag(a.y),yz-a.x*s},
             {xz-a.y*s,a.x*s+yz,diag(a.z)}}};
}

Matrix3 Matrix3::FromDirection(Vector3 direction) { // 0xb8f100
    // The original leaves an uninitialized stack vector for a near-zero
    // direction. Use zero for that temporary on the native side.
    Vector3 z{};
    direction.Normalize(z);
    float x = 1, y = 0;
    if (!(z.x >= -1.e-5f && z.x <= 1.e-5f && z.z >= -1.e-5f && z.z <= 1.e-5f)) {
        double factor = 1./std::sqrt(double(z.z)*z.z+double(z.x)*z.x);
        x = float(z.z*factor);
        y = float(-(z.x*factor));
    }
    return {{{x,y*z.y,z.x},{0,x*z.z-y*z.x,z.y},{y,-(x*z.y),z.z}}};
}

void Matrix3::Transform(const Vector3& v, Vector3& out) const { // 0xb8f1f0
    // Like SC2, write components in sequence, including for an aliased v.
    out.x = row[0].DotReverse(v);
    out.y = row[1].x*v.x + row[1].z*v.z + row[1].y*v.y;
    out.z = row[2].x*v.x + row[2].z*v.z + row[2].y*v.y;
}

void Matrix3::TransformTranspose(const Vector3& v, Vector3& out) const { // 0xb8f280
    out.x = Column(0).DotReverse(v);
    out.y = row[0].y*v.x + row[2].y*v.z + row[1].y*v.y;
    out.z = row[0].z*v.x + row[2].z*v.z + row[1].z*v.y;
}

float Matrix3::Determinant() const { // 0xb8f310
    auto a = row[0], b = row[1], c = row[2];
    return (c.y*b.x-b.y*c.x)*a.z + (b.z*c.x-b.x*c.z)*a.y + (b.y*c.z-c.y*b.z)*a.x;
}

void Matrix3::Transpose(Matrix3& out) const { // 0xb8f380
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) out.row[j][i] = LoadX87(row[i][j]);
}

Matrix4 Matrix4::FromMatrix3(const Matrix3& m) { // 0xb8ee60
    Matrix4 result{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) result.row[i][j] = LoadX87(m.row[i][j]);
    result.row[3][3] = 1;
    return result;
}

Matrix3 Matrix4::Upper3() const { // 0xb8eb30
    Matrix3 result;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) result.row[i][j] = LoadX87(row[i][j]);
    return result;
}

Matrix4& Matrix4::operator*=(float factor) { // 0xb8eed0
    for (auto& v : row)
        for (float& f : v) f *= factor;
    return *this;
}

} // namespace gpg
