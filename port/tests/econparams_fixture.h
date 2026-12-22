#pragma once
#include "float_fixture.h"
#include <cstdlib>
#include <string>

namespace econparams {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"economy parameters %d\n",line);std::abort(); }
}
inline U Label(const char* path) { return path ? U(std::strtoul(path+1,nullptr,10)):0; }
inline std::string Script(U i) {
    std::string src="imports=0 function import(path) assert(path=='/lua/ui/game/econoverlayparams.lua') "
                    "imports=imports+1 ";
    if (i%37==1) return src+"return nil end";
    if (i%37==2) return src+"return {} end";
    if (i%37==3) return src+"return {EconOverlayParams=42} end";
    if (i%37==4) return src+"return {EconOverlayParams={}} end";
    src+="return {EconOverlayParams={";
    const char* color[]={"'Red'","'00aabb'","'ff01234F'","'transparent'","'SeaGreen'","'badvalue'","23","false"};
    if (i&1) src+="positiveColor="+std::string(color[(i>>5)%8])+",";
    if (i&2) src+="negativeColor="+std::string(color[(i>>3)%8])+",";
    const char* names[]={"leftTexture","midTexture","rightTexture"};
    for (U j=0;j<3;++j) if ((i>>j)&4)
        src+=std::string(names[j])+"='t"+std::to_string(i*4+j+1)+".dds',";
    const char* font[]={"'Courier New'","'Arial'","'Long font name for heap storage'","''","'D\\000E'"};
    const char* size[]={"22","-32.875","12.999","'20.25'","false","2147483648","1e24","-0.125"};
    if (i&32) src+="fontName="+std::string(font[(i>>2)%5])+",";
    if (i&64) src+="fontSize="+std::string(size[(i>>3)%8])+",";
    if (i&128) src+="energyTopOffset="+std::to_string(int(i%53)-17)+".25,";
    if (i&256) src+="massTopOffset='"+std::to_string(int(i%87)-51)+".875',";
    return src+"}} end";
}
template<class Action> int Run(int argc,char** argv,Action action) {
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        std::printf("%x:",i);
        action(Script(i));
        std::puts("");
    }
    return 0;
}
} // namespace econparams
