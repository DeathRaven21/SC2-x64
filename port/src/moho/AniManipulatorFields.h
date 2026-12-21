#pragma once
#include "gpg/Archive.h"
#include "../gpg/FloatMath.h"

namespace Moho::ani_fields {
template<class T> void Field(gpg::ReadArchive& a,T& v) {
    gpg::RRef owner{};
    a.Read(gpg::RTYPE_Of<T>(),&v,&owner);
}
template<class T> void Field(gpg::WriteArchive& a,T& v) {
    gpg::RRef owner{};
    a.Write(gpg::RTYPE_Of<T>(),&v,&owner);
}

inline void Value(gpg::ReadArchive& a,float& v) { a.ReadFloat(&v); }
inline void Value(gpg::ReadArchive& a,int& v) { a.ReadInt(&v); }
inline void Value(gpg::ReadArchive& a,bool& v) { a.ReadBool(&v); }
inline void Value(gpg::WriteArchive& a,float v) { a.WriteFloat(gpg::LoadX87(v)); }
inline void Value(gpg::WriteArchive& a,int v) { a.WriteInt(v); }
inline void Value(gpg::WriteArchive& a,bool v) { a.WriteBool(v); }
} // namespace Moho::ani_fields
