#include "ConsoleVariables.h"
#include "gpg/Str.h"
#include "gpg/Decimal.h"
#include <climits>
#include <cstdlib>
#include <cstring>
#include <type_traits>

namespace Moho {
namespace {

bool Is(const std::string& word,const char* key) {
    return _stricmp(word.c_str(),key)==0;
}

void Apply(const char* name,bool& value,const ConsoleArgs& args) { // 0x421340
    if (args.size()<2) {
        value=!value;
        ConsolePrint("toggled %s is now %s",name,value?"on":"off");
        return;
    }
    const auto& word=args[1];
    if (word=="=") {
        if (args.size()>=3) value=std::atoi(args[2].c_str())!=0;
    } else if (Is(word,"on") || Is(word,"true")) value=true;
    else if (Is(word,"off") || Is(word,"false")) value=false;
    else if (Is(word,"show")) ConsolePrint("bool %s is %s",name,value?"on":"off");
    else if (Is(word,"tog")) value=!value;
    else value=std::atoi(word.c_str())!=0;
}

template<class T> int ParseInteger(const char* text) {
    if constexpr (std::is_same_v<T,unsigned>) return gpg::STR_Atoi(text);
    else return std::atoi(text);
}

// 0x421520, 0x4218c0, 0x421c80. Add, subtract and multiply wrap at
// the storage width. The byte case uses a zero-extended signed dividend.
template<class T> void Apply(const char* name,T& value,const ConsoleArgs& args) {
    if (args.size()<2) {
        if constexpr (std::is_same_v<T,int>) ConsolePrint("int %s == %d",name,value);
        else if constexpr (std::is_same_v<T,unsigned>) ConsolePrint("uint32 %s == %u (%x)",name,value,value);
        else ConsolePrint("uint8 %s == %d",name,int(value));
        return;
    }
    const auto& word=args[1];
    if (word!="=" && word!="+=" && word!="-=" && word!="*=" && word!="/=" &&
        word!="%=" && word!="&=" && word!="|=" && word!="^=") {
        if (Is(word,"on") || Is(word,"true")) value=1;
        else if (Is(word,"off") || Is(word,"false")) value=0;
        else if (Is(word,"tog")) value=T(!value);
        else value=T(ParseInteger<T>(word.c_str()));
        return;
    }
    if (args.size()<3) return;
    const int arg=ParseInteger<T>(args[2].c_str());
    const unsigned lhs=unsigned(value),rhs=unsigned(arg);
    if (word=="=") value=T(arg);
    else if (word=="+=") value=T(lhs+rhs);
    else if (word=="-=") value=T(lhs-rhs);
    else if (word=="*=") value=T(lhs*rhs);
    else if (word=="&=") value=T(lhs&rhs);
    else if (word=="|=") value=T(lhs|rhs);
    else if (word=="^=") value=T(lhs^rhs);
    else if (arg) {
        if constexpr (std::is_same_v<T,unsigned>) {
            value=word=="/=" ? lhs/rhs : lhs%rhs;
        } else if (!(int(value)==INT_MIN && arg==-1)) {
            value=T(word=="/=" ? int(value)/arg : int(value)%arg);
        }
    }
}

void Apply(const char* name,float& value,const ConsoleArgs& args) { // 0x422010
    if (args.size()<2) {
        ConsolePrint("float %s == %.4f",name,double(value));
        return;
    }
    const auto& word=args[1];
    const bool op=word=="=" || word=="+=" || word=="-=" || word=="*=" || word=="/=";
    if (op && args.size()<3) return;
    // _atof returns a double in ST(0). Perform the operation before
    // rounding to the destination float.
    const double arg=gpg::STR_Atof(args[op?2:1].c_str());
    if (word=="+=") value=float(double(value)+arg);
    else if (word=="-=") value=float(double(value)-arg);
    else if (word=="*=") value=float(double(value)*arg);
    else if (word=="/=") value=float(double(value)/arg);
    else value=float(arg);
}

void Apply(const char* name,std::string& value,const ConsoleArgs& args) { // 0x422220
    if (args.size()<2) ConsolePrint("string %s == %s",name,value.c_str());
    else if (args[1]!="=") value=args[1].c_str();
    else if (args.size()>=3) value=args[2].c_str();
}

} // namespace

template<class T> void TConVar<T>::Execute(const ConsoleArgs& args) {
    ApplyArgs(Name(),mValue,args);
}

template<class T> void TConVar<T>::ApplyArgs(const char* name,T& value,const ConsoleArgs& args) {
    Apply(name,value,args);
}

template class TConVar<bool>;          // 0x423a00, 0x423a30
template class TConVar<int>;           // 0x423a50, 0x423a80
template class TConVar<unsigned>;      // 0xa055c0, 0xa055f0
template class TConVar<unsigned char>; // 0x423ae0, 0x423b30
template class TConVar<float>;         // 0x423b90, 0x423bc0
template class TConVar<std::string>;   // 0x423be0, 0x423c10

TestConsoleVariables::TestConsoleVariables(Console& c)
    : mBoolean(c,"con_TestVarBool","Test variable - not used.",boolean),
      mInteger(c,"con_TestVar","Test variable - not used.",integer),
      mByte(c,"con_TestVarUByte","Test variable - not used.",byte),
      mNumber(c,"con_TestVarFloat","Test variable - not used.",number),
      mText(c,"con_TestVarStr","Test variable - not used.",text) {}

} // namespace Moho
