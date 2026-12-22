#pragma once
#include "simarmy_fixture.h"
#include <cstring>
#include <vector>

namespace strategypoints {
using simarmy::Require;
using simarmy::U;
struct Sample {
    U i;
    U IntelCount() const { return i%17; }
    U Count() const { return (i/17)%19; }
    float Value(U j,U component) const {
        return (int((i*101+j*23+component*7)%4093)-2050)*.03125f;
    }
    template<class T> void FillIntel(T& p,U j,bool vector=false) const {
        p.mRadar=i*4097+j;
        p.mSonar=0xfffffffeu-j;
        p.mLOS=0x80000000u+i*1024-j;
        p.mPosition={Value(j,0),Value(j,1),Value(j,2)};
        if (vector && Special(j)) SetSpecial(p.mPosition.y);
    }
    template<class T> void Fill(T& p,U j,bool vector=false) const {
        p.position={Value(j,3),Value(j,4),Value(j,5)};
        p.priority=Value(j,6);
        p.distance=Value(j,7);
        p.threat=Value(j,8);
        if (vector && Special(j)) SetSpecial(p.threat);
    }
    bool Special(U j) const { return j==0 && i%4==1; }
    void SetSpecial(float& value) const {
        U bits=0x7f804123;
        std::memcpy(&value,&bits,4);
    }
    // The floating-point serializers quiet signaling NaNs on output.
    // Restore the signaling payload to test the vector reader separately.
    void RestorePayload(FILE* file,long length) const {
        if (!Special(0)) return;
        Require(length>0);
        std::vector<unsigned char> bytes(static_cast<std::size_t>(length));
        std::rewind(file);
        Require(std::fread(bytes.data(),1,bytes.size(),file)==bytes.size());
        U count=0;
        for (std::size_t k=0;k+4<=bytes.size();++k) {
            U bits;
            std::memcpy(&bits,bytes.data()+k,4);
            if (bits==0x7fc04123) {
                bytes[k+2]=0x80;
                ++count;
            }
        }
        Require(count==U(IntelCount()!=0)+U(Count()!=0));
        std::rewind(file);
        Require(std::fwrite(bytes.data(),1,bytes.size(),file)==bytes.size());
        std::rewind(file);
    }
    void TraceSpecial(const float& value) const {
        U bits;
        std::memcpy(&bits,&value,4);
        std::printf(" %08x",bits);
    }
    template<class T> void CheckIntel(const T& p,U j,bool vector=false) const {
        T ref{};
        FillIntel(ref,j);
        Require(p.mRadar==ref.mRadar && p.mSonar==ref.mSonar && p.mLOS==ref.mLOS);
        Require(p.mPosition.x==ref.mPosition.x && p.mPosition.z==ref.mPosition.z);
        if (vector && Special(j)) TraceSpecial(p.mPosition.y);
        else Require(p.mPosition.y==ref.mPosition.y);
    }
    template<class T> void Check(const T& p,U j,bool vector=false) const {
        T ref{};
        Fill(ref,j);
        Require(p.position.x==ref.position.x && p.position.y==ref.position.y && p.position.z==ref.position.z);
        Require(p.priority==ref.priority && p.distance==ref.distance);
        if (vector && Special(j)) TraceSpecial(p.threat);
        else Require(p.threat==ref.threat);
    }
};
} // namespace strategypoints
