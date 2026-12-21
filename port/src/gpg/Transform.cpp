#include "gpg/Geometry.h"

namespace gpg {

void Matrix4::Decompose(Quaternion& rotation, Vector3& position) const { // 0xb90050
    rotation = Quaternion::FromMatrix(*this);
    position = {row[0][3],row[1][3],row[2][3]};
}

Matrix4 Matrix4::Compose(const Quaternion& rotation, Vector3 position) { // 0xb90100
    Matrix4 out = rotation.ToMatrix4();
    for (int i = 0; i < 3; ++i) out.row[i][3] = position[i];
    return out;
}

Vector3 Matrix4::Forward() const { // 0xb90130
    return {row[0][2],row[1][2],row[2][2]};
}

Matrix4 Matrix4::FromDirection(Vector3 direction) { // 0xb90170
    return FromMatrix3(Matrix3::FromDirection(direction));
}

void Matrix4::Decompose(Vector3& direction, Vector3& position) const { // 0xb90240
    direction = Forward();
    position = {row[0][3],row[1][3],row[2][3]};
}

Matrix4 Matrix4::FromDirection(Vector3 direction, Vector3 position) { // 0xb902c0
    Matrix4 out = FromDirection(direction);
    for (int i = 0; i < 3; ++i) out.row[i][3] = position[i];
    return out;
}

void Matrix4::Transform(const Vector4& v, Vector4& out) const { // 0xb90300
    for (int i = 0; i < 4; ++i) {
        auto m = row[i];
        float x = m[0]*v.x, y = m[1]*v.y, z = m[2]*v.z, w = m[3]*v.w;
        out[i] = i == 0 ? y+w+z+x : y+x+w+z;
    }
}

namespace {
float Dot3(const float* m, const Vector3& v, int i) {
    float x = m[0]*v.x, y = m[1]*v.y, z = m[2]*v.z;
    return i == 0 ? z+y+x : x+z+y;
}
}

void Matrix4::TransformPoint(const Vector3& v, Vector4& out) const { // 0xb903f0
    for (int i = 0; i < 4; ++i) out[i] = Dot3(row[i],v,i)+row[i][3];
}

void Matrix4::TransformPoint(const Vector3& v, Vector3& out) const { // 0xb904c0
    for (int i = 0; i < 3; ++i) out[i] = Dot3(row[i],v,i)+row[i][3];
}

void Matrix4::TransformDirection(const Vector3& v, Vector3& out) const { // 0xb90560
    for (int i = 0; i < 3; ++i) out[i] = Dot3(row[i],v,i);
}

void Matrix4::TransformDirectionTranspose(const Vector3& v, Vector3& out) const { // 0xb905f0
    for (int i = 0; i < 3; ++i) {
        float x = row[0][i]*v.x, y = row[1][i]*v.y, z = row[2][i]*v.z;
        out[i] = i == 0 ? z+y+x : z+x+y;
    }
}

} // namespace gpg
