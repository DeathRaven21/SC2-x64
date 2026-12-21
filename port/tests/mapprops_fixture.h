#pragma once
#include "map_bdf.h"
#include <cstdio>
#include <fcntl.h>
#include <io.h>
#include <string>

namespace mapprops {
using U=std::uint32_t;
inline void Verify(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"mapprops at %u\n",line);std::abort(); }
}
inline constexpr const char* variable="WLD_IgnorePropsWhenLoading";
struct Record {
    std::string name;
    float pose[7]={1,0,0,0,0,0,0};
    float scale=1;
    U flags=0;
};
inline Bytes Build(const std::vector<Record>& records) {
    const U count=U(records.size());
    Bytes raw(28+44*count);
    Put(raw,0,4);
    Put(raw,4,count);
    std::vector<U> slots;
    if (count) {
        slots.push_back(8);
        Put(raw,8,28);
    }
    for (U i=0;i<count;++i) {
        const auto& p=records[i];
        U pos=28+44*i;
        std::memcpy(raw.data()+pos,p.pose,28);
        std::memcpy(raw.data()+pos+28,&p.scale,4);
        slots.push_back(pos+32);
        Put(raw,pos+32,U(raw.size()));
        Put(raw,pos+36,0x3f800000);
        Put(raw,pos+40,p.flags);
        raw.insert(raw.end(),p.name.begin(),p.name.end());
        raw.push_back(0);
        while (raw.size()%4) raw.push_back(0);
    }
    Bytes file(32+((4*U(slots.size()+1)+31)&~31u));
    std::memcpy(file.data(),"MFDB",4);
    Put(file,4,7);Put(file,24,U(slots.size()));Put(file,28,1);
    for (U i=0;i<slots.size();++i) Put(file,32+4*i,slots[i]);
    AppendStoredBody(file,raw);
    return file;
}
inline void Emit(const char* name,const void* pose,float scale,bool flag) {
    std::fwrite(name,1,std::strlen(name)+1,stdout);
    std::fwrite(pose,1,28,stdout);
    std::fwrite(&scale,1,4,stdout);
    std::putchar(flag);
}

template<class Driver> int Run(int argc,char** argv) {
    using mapbdf::payload;
    _setmode(_fileno(stdout),_O_BINARY);
    mapbdf::Reader input;
    if (argc>1 && !std::strcmp(argv[1],"--maps")) {
        _setmode(_fileno(stdin),_O_BINARY);
        U length;
        while (std::fread(&length,4,1,stdin)==1) {
            Verify(length && length<=(64u<<20));
            payload.resize(length);
            Verify(std::fread(payload.data(),1,length,stdin)==length);
            Driver driver(input);
            for (int mode=0;mode<=4;++mode) driver.Sample(mode);
            std::fflush(stdout);
        }
        return 0;
    }
    Driver::Console();
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (U id=0;id<n;++id) {
        std::vector<Record> records((id*37)%131);
        for (U i=0;i<records.size();++i) {
            auto& item=records[i];
            item.name=i%3 ? "/props/long_directory/tree"+std::to_string(i%11)+"_prop.bp":"RoCK";
            item.pose[0]=i%2 ? 1.f:0.f;
            item.pose[2]=i%2 ? 0.f:1.f;
            item.pose[4]=float(i+2);item.pose[5]=float(int(id%13)-6)/8.f;item.pose[6]=float(i%96+70);
            item.scale=.25f+float((3*i+id)%9)*.0625f;
            item.flags=(i+id)&7;
        }
        payload=Build(records);
        Driver driver(input);
        for (int mode:{0,1,2,3,4,5,-1}) driver.Sample(mode);
    }
    Driver::Finish();
    return 0;
}
} // namespace mapprops
