#pragma once

namespace gpg {

void SinCos(float angle, float& sine, float& cosine); // 0xb8e7d0
inline float Reciprocal(float value) { return 1.f/value; } // 0xb8e7f0
inline bool GreaterEqual(float a, float b) { return a >= b; } // 0xb8e800
inline bool NearOne(float x, float tolerance) { // 0xb8e810
    float d = x-1.f;
    return d >= -tolerance && d <= tolerance;
}

struct Vector3 {
    float x,y,z;
    float& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; }
    float operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
    Vector3 operator+(Vector3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vector3& operator+=(Vector3 b) { x=b.x+x; y=b.y+y; z=b.z+z; return *this; } // 0x7aefc0
    Vector3 operator-(Vector3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vector3 operator*(float s) const { return {x*s,y*s,z*s}; }
    Vector3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; } // 0xb83d10
    static Vector3 Slerp(Vector3 from, Vector3 to, float t);
    void SlerpTo(Vector3 other, float t);
    void Normalize(Vector3& out) const; // 0xb8e890
    float DotReverse(Vector3 b) const; // 0xb8e940
    float Dot(Vector3 b) const { return x*b.x + y*b.y + z*b.z; }
};

struct Matrix3 {
    Vector3 row[3];
    static Matrix3 Interpolate(const Matrix3& a, const Matrix3& b, float t);
    static Matrix3 FromColumns(Vector3 a, Vector3 b, Vector3 c);
    static Matrix3 Diagonal(Vector3 d);
    static Matrix3 FromAxisAngle(Vector3 axis, float angle);
    static Matrix3 FromDirection(Vector3 direction);
    Matrix3& operator*=(float factor);
    Matrix3 Orthonormalized() const;
    void Orthonormalize();
    bool IsIdentity(float tolerance) const;
    bool IsOrthonormal(float tolerance) const;
    void Inverse(Matrix3& out) const;
    Matrix3 operator-() const;
    Matrix3 operator+(const Matrix3& b) const;
    Matrix3 operator-(const Matrix3& b) const;
    void MultiplyTo(const Matrix3& b, Matrix3& out) const;
    Matrix3 operator*(float factor) const;
    Matrix3 operator/(float divisor) const;
    void Transform(const Vector3& v, Vector3& out) const;
    void TransformTranspose(const Vector3& v, Vector3& out) const;
    float Determinant() const;
    void Transpose(Matrix3& out) const;
    Matrix3 operator*(const Matrix3& right) const; // 0xb853a0
    Vector3 Column(int i) const { return {row[0][i],row[1][i],row[2][i]}; }
};

struct Quaternion;
struct Vector4 {
    float x,y,z,w;
    float& operator[](int i) { return i == 0 ? x : i == 1 ? y : i == 2 ? z : w; }
};
static_assert(sizeof(Vector4) == 16);

struct Matrix4 {
    float row[4][4];
    static Matrix4 FromMatrix3(const Matrix3& m);
    Matrix3 Upper3() const;
    void Decompose(Quaternion& rotation, Vector3& position) const;
    static Matrix4 Compose(const Quaternion& rotation, Vector3 position);
    Vector3 Forward() const;
    static Matrix4 FromDirection(Vector3 direction);
    static Matrix4 FromDirection(Vector3 direction, Vector3 position);
    void Decompose(Vector3& direction, Vector3& position) const;
    void Transform(const Vector4& v, Vector4& out) const;
    void TransformPoint(const Vector3& v, Vector4& out) const;
    void TransformPoint(const Vector3& v, Vector3& out) const;
    void TransformDirection(const Vector3& v, Vector3& out) const;
    void TransformDirectionTranspose(const Vector3& v, Vector3& out) const;
    Matrix4& operator*=(float factor);
};
static_assert(sizeof(Matrix4) == 64);

struct Quaternion {
    float x,y,z,w;
    Matrix3 ToMatrix() const;
    Matrix4 ToMatrix4() const;
    static Quaternion FromMatrix(const Matrix3& matrix);
    static Quaternion FromMatrix(const Matrix4& matrix);
    static Quaternion FromDirection(Vector3 direction);
    static Quaternion FromEuler(Vector3 angles);
    Vector3 ToEuler() const;
    static Quaternion FromAxisAngle(Vector3 axis, float angle);
    Vector3 Forward() const;
    Quaternion NormalizedConjugate() const;
    static Quaternion Slerp(Quaternion a, Quaternion b, float t);
    float LengthSquared() const { return x*x + y*y + z*z + w*w; }
    void Normalize(Quaternion& dest) const; // 0xb84170
};

struct Sphere {
    Vector3 center;
    float radius;
    void Merge(const Sphere& other); // 0xb842f0
    void Grow(const Sphere& other);  // 0xb84410, keep center
};

struct AxisAlignedBox {
    Vector3 low, high;
    void Corners(Vector3* dest) const; // 0xb84450
    Vector3 Center() const { return (high+low)*0.5f; } // 0xb84520
    void Merge(const AxisAlignedBox& other); // 0xb84560
};

struct OrientedBox {
    Vector3 center;
    Matrix3 axes; // each axis is a column
    Vector3 extent;
    void Corners(Vector3* dest) const; // 0xb845f0
};

static_assert(sizeof(Vector3) == 12 && sizeof(Quaternion) == 16 && sizeof(Matrix3) == 36);
static_assert(sizeof(Sphere) == 16 && sizeof(AxisAlignedBox) == 24 && sizeof(OrientedBox) == 60);

} // namespace gpg
