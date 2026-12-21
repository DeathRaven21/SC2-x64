#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
namespace depositslua {
using U=unsigned;
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    const char* kinds[]={"'Mass'","'Hydrocarbon'","'mass'","'Undefined'","'Max'",
                         "'RESTYPE_Hydrocarbon'","'Mass\\000foo'","17"};
    const char* sizes[]={"6","1.5","-.75","-3.5","'8.9'","false","nil","'xyz'","0","5"};
    for (U i=0;i<n;++i) {
        std::string x=std::to_string(int(i*31%1440)-12)+".5";
        std::string z=i%7 ? std::to_string(int(i*9%1440)-12)+".125":"'23.75'";
        std::string size=sizes[i/8%10];
        std::string args=kinds[i%8],result=args;
        if (i%19!=1) {
            args+=","+x+",nil,"+z;
            result=z;
            if (i%19!=2) {
                args+=","+size;
                result=size;
                if (i%13==0) { args+=",'sentinel'"; result="'sentinel'"; }
            }
        }
        if (result=="17") result="'17'";
        std::string chunk="local a=CreateResourceDeposit("+args+") assert(a=="+result+")";
        d.Run(chunk);
        d.Show(i);
    }
    return 0;
}
} // namespace depositslua
