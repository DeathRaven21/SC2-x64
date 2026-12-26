#include "LuaVectorMath.h"
#include "SimPrecision.h"
#include "GridLine.h"
#include "LuaVectors.h"
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace draw {
using Vec=gpg::Vector3;

double Asin(float value) {
    // The x87 CRT entry at 0xf124f0 uses FPATAN on x and the positive
    // square root. Preserve signed zero and the original domain result.
    const double x=value;
    if (std::isnan(x)) return x+x;
    if (x>1 || x< -1) return -std::numeric_limits<double>::quiet_NaN();
    const double y=SimPrecision::Single() ? std::sqrt((1.f+value)*(1.f-value))
                                          : std::sqrt((1+x)*(1-x));
    double result;
    __asm__ volatile("fldl %1\n\tfldl %2\n\tfpatan\n\tfstpl %0"
                     : "=m"(result) : "m"(x),"m"(y) : "st","st(1)");
    return result;
}

double Acos(double x) {
    // The x87 CRT entry at 0xf0e820 accepts a double. It uses FPATAN on
    // sqrt((1+x)*(1-x)), x and returns the indefinite for domain errors.
    if (std::isnan(x)) return x+x;
    if (x>1 || x< -1) return -std::numeric_limits<double>::quiet_NaN();
    const double y=SimPrecision::Single() ? std::sqrt(float(1+x)*float(1-x))
                                          : std::sqrt((1+x)*(1-x));
    double result;
    __asm__ volatile("fldl %1\n\tfldl %2\n\tfpatan\n\tfstpl %0"
                     : "=m"(result) : "m"(y),"m"(x) : "st","st(1)");
    return result;
}

static Rotation HalfAngle(Vec axis,float half) {
    const float s=float(Sine(half));                                           // 0x50da50
    return {float(Cosine(half)),axis.x*s,axis.y*s,axis.z*s};                    // 0x50da60
}

Rotation AxisAngle(Vec axis,float radians) {
    return HalfAngle(axis,radians*.5f);
}

// The three column helpers double the final sums, whereas ToMatrix
// doubles individual quaternion components before multiplying.
Vec RotateY(Rotation q) {
    return {(q.y*q.x-q.w*q.z)*2,1-(q.z*q.z+q.x*q.x)*2,(q.z*q.y+q.w*q.x)*2};
}
Vec RotateZ(Rotation q) {
    return {(q.w*q.y+q.z*q.x)*2,(q.z*q.y-q.w*q.x)*2,1-(q.y*q.y+q.x*q.x)*2};
}
Vec RotateX(Rotation q) {
    return {1-(q.z*q.z+q.y*q.y)*2,(q.w*q.z+q.y*q.x)*2,(q.z*q.x-q.w*q.y)*2};
}

bool SetMagnitude(Vec& v,float magnitude) {
    const float square=v.Dot(v);
    if (!(square>0)) return false;
    if (SimPrecision::Single()) {
        v*=magnitude/std::sqrt(square);
        return true;
    }
    const double factor=double(magnitude)/Sqrt(square);
    v={float(v.x*factor),float(v.y*factor),float(v.z*factor)};
    return true;
}

double LengthSq(Point2 v) {
    if (SimPrecision::Single()) return v.x*v.x+v.y*v.y;
    return double(v.x)*v.x+double(v.y)*v.y;
}
float DistanceSq(Point2 a,Point2 b) {
    auto d=a-b;
    return d.x*d.x+d.y*d.y;
}
float LengthSqXZ(Vec v) { return v.x*v.x+v.z*v.z; }
float DistanceSqXZ(Vec a,Vec b) {
    auto d=a-b;
    return d.z*d.z+d.x*d.x;
}
static double VectorRoot(float square) {
    return SimPrecision::Single() ? std::sqrt(square) : Sqrt(square);
}
double LengthXZ(Vec v) { return VectorRoot(LengthSqXZ(v)); }
double DistanceXZ(Vec a,Vec b) { return VectorRoot(DistanceSqXZ(a,b)); }
double Length(Point2 v) { return VectorRoot(v.x*v.x+v.y*v.y); }
double Distance(Point2 a,Point2 b) { return VectorRoot(DistanceSq(a,b)); }
} // namespace draw

namespace {
using Vec=gpg::Vector3;
using State=lua_State*;

Vec Vector(State L,int i=1) { return SCR_ReadVector3(LuaObject(L,i)); }
draw::Rotation Quat(State L) { return SCR_ReadRotation(LuaObject(L,1)); }
float Scalar(State L,int i) { return LuaArgument(L,i).ToNumber(); }
int Return(State L,float value) {
    lua_pushnumber(L,value);
    return 1;
}
int Return(State L,Vec value) {
    SCR_VectorObject(L,value).PushArgument(L);
    return 1;
}

int QRotate(State L) {                                                         // 0x505e50
    auto q=Quat(L);
    return Return(L,q.Rotate(Vector(L,2)));
}

float Dist3Sq(State L) {
    auto d=Vector(L)-Vector(L,2);
    return d.DotReverse(d); // Lua distances accumulate z,y,x
}
float Dist2Sq(State L) {
    const float y=Scalar(L,2)-Scalar(L,4);
    const float x=Scalar(L,1)-Scalar(L,3);
    return y*y+x*x;
}
float DistSqXZ(State L) { return draw::LengthSqXZ(Vector(L)-Vector(L,2)); }
int VDist3(State L) { return Return(L,float(draw::Sqrt(Dist3Sq(L)))); }          // 0x506080
int VDist3Sq(State L) { return Return(L,Dist3Sq(L)); }                          // 0x506290
int VDist2(State L) { return Return(L,float(draw::Sqrt(Dist2Sq(L)))); }          // 0x506490
int VDist3XZ(State L) { return Return(L,float(draw::Sqrt(DistSqXZ(L)))); }       // 0x506630
int VDist3XZSq(State L) { return Return(L,DistSqXZ(L)); }                        // 0x506830
int VDist2Sq(State L) { return Return(L,Dist2Sq(L)); }                          // 0x506a20
int VDot(State L) { return Return(L,Vector(L).DotReverse(Vector(L,2))); }        // 0x506bb0
int VCross(State L) { return Return(L,draw::Cross(Vector(L),Vector(L,2))); }    // 0x506da0
int VDiff(State L) { return Return(L,Vector(L)-Vector(L,2)); }                  // 0x507020
int VAdd(State L) { return Return(L,Vector(L)+Vector(L,2)); }                   // 0x507270
int VMult(State L) { return Return(L,Vector(L)*Scalar(L,2)); }                  // 0x5074c0
int VNormal(State L) { return Return(L,draw::Unit(Vector(L))); }                // 0x5076c0
int VLength(State L) { return Return(L,float(draw::Length(Vector(L)))); }       // 0x507900
int VLengthSq(State L) {                                                        // 0x507a80
    auto v=Vector(L);
    return Return(L,v.Dot(v)); // Lua lengths accumulate x,y,z
}
int VLengthXZ(State L) { return Return(L,float(draw::LengthXZ(Vector(L)))); }   // 0x507bf0
int VLengthXZSq(State L) { return Return(L,draw::LengthSqXZ(Vector(L))); }      // 0x507d60
int VSetMagnitude(State L) {                                                    // 0x507ec0
    auto v=Vector(L);
    draw::SetMagnitude(v,Scalar(L,2));
    return Return(L,v);
}
int VPerpDot(State L) {                                                         // 0x5080a0
    auto a=Vector(L),b=Vector(L,2);
    return Return(L,b.z*a.x-b.x*a.z);
}
int VRotateX(State L) { return Return(L,draw::RotateX(Quat(L))); }              // 0x508280
int VRotateZ(State L) { return Return(L,draw::RotateZ(Quat(L))); }              // 0x508490
int VRotateY(State L) { return Return(L,draw::RotateY(Quat(L))); }              // 0x5086a0
int VRotateAxisAngle(State L) {                                                 // 0x5088b0
    auto v=Vector(L),axis=Vector(L,2);
    draw::Normalize(axis);
    // 0x508a19 keeps the product in ST(0) through the half-angle
    // multiply. Rounding radians first changes subnormal inputs.
    auto q=draw::HalfAngle(axis,Scalar(L,3)*(draw::RadiansPerDegree*.5f));
    return Return(L,q.Rotate(v));
}
int VAngleBetween(State L) {                                                    // 0x508b70
    auto a=Vector(L),b=Vector(L,2);
    // Only the dot and the second length are rounded to binary32 before
    // division. The cosine is not clamped even for parallel vectors.
    const float dot=float(draw::Dot(a,b));
    const float lb=float(draw::Sqrt(b.DotReverse(b)));
    if (SimPrecision::Single()) return Return(L,float(draw::Acos(dot/(std::sqrt(a.DotReverse(a))*lb))));
    const double la=draw::Sqrt(a.DotReverse(a));
    return Return(L,float(draw::Acos(dot/(la*lb))));
}
int MATH_IRound(State L) { return Return(L,float(RoundToInt(Scalar(L,1)))); }    // 0x508de0
int MATH_Lerp(State L) {                                                       // 0x508ec0
    LuaStack args(L);
    if (args.Top()==3) {
        const float b=args[3].ToNumber(),a=args[2].ToNumber();
        return Return(L,(b-a)*args[1].ToNumber()+a);
    }
    if (args.Top()==5) {
        const float b=args[5].ToNumber(),a=args[4].ToNumber();
        const float lo=args[2].ToNumber();
        const float t=(args[1].ToNumber()-lo)/(args[3].ToNumber()-lo);
        return Return(L,t*(b-a)+a);
    }
    lua_pushnil(L);
    return 1;
}

// Keep LuaPlus input errors inside pcall. Drop all owning values and the
// exception object before Lua unwinds the C callback.
template<int (*Fn)(State)>
int Invoke(State L) {
    try { return Fn(L); }
    catch (const LuaRuntimeError& error) { lua_pushstring(L,error.what()); }
    return lua_error(L);
}
} // namespace

// Each binding has a LuaPlus adapter 0x10 bytes before its registration
// function. The ordinary Lua C callback receives the native state directly.
const LuaBinding LuaVectorMathBindings[26]={
    {"QRotate","Rotate a vector by quat",Invoke<QRotate>},                    // 0x505df0
    {"VDist3","Distance between two 3d points (v1,v2)",Invoke<VDist3>},       // 0x506020
    {"VDist3Sq","Square of Distance between two 3d points (v1,v2)",Invoke<VDist3Sq>},// 0x506230
    {"VDist2","Distance between two 2d points (x1,y1,x2,y2)",Invoke<VDist2>}, // 0x506430
    {"VDist3XZ","Distance between two 3d points exluding Y distance (v1,v2)",Invoke<VDist3XZ>},// 0x5065d0
    {"VDist3XZSq","Distance between two 3d points exluding Y distance (v1,v2)",Invoke<VDist3XZSq>},// 0x5067d0
    {"VDist2Sq","Square of Distance between two 2d points (x1,y1,x2,y2)",Invoke<VDist2Sq>},// 0x5069c0
    {"VDot","Dot product of two vectors",Invoke<VDot>},                       // 0x506b50
    {"VCross","Cross product of two vectors",Invoke<VCross>},                 // 0x506d40
    {"VDiff","Difference of two vectors",Invoke<VDiff>},                      // 0x506fc0
    {"VAdd","Addition of two vectors",Invoke<VAdd>},                          // 0x507210
    {"VMult","Multiplication of vector with scalar",Invoke<VMult>},           // 0x507460
    {"VNormal","Normalization of vector",Invoke<VNormal>},                    // 0x507660
    {"VLength","Get the magnitude/length of a vector",Invoke<VLength>},       // 0x5078a0
    {"VLengthSq","Get the squared magnitude/length of a vector",Invoke<VLengthSq>},// 0x507a20
    {"VLengthXZ","Get the magnitude/length of the XZ vector components",Invoke<VLengthXZ>},// 0x507b90
    {"VLengthXZSq","Get the squared magnitude/length of the XZ vector components",Invoke<VLengthXZSq>},// 0x507d00
    {"VSetMagnitude","Set the magnitude of a vector",Invoke<VSetMagnitude>},  // 0x507e60
    {"VPerpDot","Perp dot product of two vectors",Invoke<VPerpDot>},          // 0x508040
    {"VRotateX","Get 'side' direction of quat",Invoke<VRotateX>},             // 0x508220
    {"VRotateZ","Get 'forward' direction of quat",Invoke<VRotateZ>},          // 0x508430
    {"VRotateY","Get 'up' direction of quat",Invoke<VRotateY>},               // 0x508640
    {"VRotateAxisAngle","Rotate a vector about an axis by an angle",Invoke<VRotateAxisAngle>},// 0x508850
    {"VAngleBetween","Angle between two vectors",Invoke<VAngleBetween>},      // 0x508b10
    {"MATH_IRound","Round a number to the nearest integer",Invoke<MATH_IRound>},// 0x508d80
    {"MATH_Lerp","MATH_Lerp(s, a, b) or MATH_Lerp(s, sMin, sMax, a, b) -> number -- linear interpolation from a (at s=0 or s=sMin) to b (at s=1 or s=sMax)",Invoke<MATH_Lerp>},// 0x508e60
};
void RegisterLuaVectorMath(lua_State* state) {                                 // 0x1066690..0x1066820
    RegisterLuaBindings(state,LuaVectorMathBindings,26,nullptr);
}
} // namespace Moho
