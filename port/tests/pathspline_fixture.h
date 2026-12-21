#pragma once
#include "simarmy_fixture.h"
#include <cstring>

namespace pathspline {
using simarmy::Require;
using simarmy::U;
struct Sample {
    U trial;
    U Size() const {
        constexpr U counts[]={0,1,2,4,5,9,15,18,19,20,21,23,25,33,41,60};
        return counts[trial%16];
    }
    float Value(U j,U part) const {
        if (!(trial%31) && !part) return -0.f;
        return (int((trial*101+j*23+part*7)%4093)-2050)*.03125f;
    }
    template<class T> void Fill(T& point,U index) const {
        point.mPosition={Value(index,1),Value(index,2),Value(index,3)};
        point.mVelocity={Value(index,4),Value(index,5),Value(index,6)};
        point.mState=decltype(point.mState)(trial%3 ? (trial+index)%9 : trial+index+0x80000000u);
    }
    template<class T> void FillTail(T& path) const {
        path.mUnknown240=trial*31+2;
        path.mUnknown244=0xffff0000u-trial;
        path.mType=decltype(path.mType)(trial%5 ? trial%4 : -1);
        Fill(path.mContinue,103);
        path.mContinue.mAcceleration={Value(104,0),Value(104,1),Value(104,2)};
    }
    template<class T> void Verify(T& path) const {
        T expected;
        FillTail(expected);
        Require(path.mUnknown240==expected.mUnknown240 && path.mUnknown244==expected.mUnknown244 &&
                path.mType==expected.mType && !std::memcmp(&path.mContinue,&expected.mContinue,40));
        for (U j=0;j<Size();++j) {
            typename T::Point point;
            Fill(point,j);
            Require(!std::memcmp(&path.At(j),&point,28));
        }
    }
    // Both insert branches, shrinking over existing storage, forced
    // reallocation and a reset that must preserve the continuation record.
    template<class T> void Prepare(T& path) const {
        path.CheckSize(0,20);
        path.Resize(6);
        for (U j=0;j<6;++j) {
            auto& point=path.At(j);
            Require(int(point.mState)==7 && point.mPosition.x==0 && point.mPosition.y==0 &&
                    point.mPosition.z==0 && point.mVelocity.x==0 && point.mVelocity.y==0 &&
                    point.mVelocity.z==0);
            Fill(point,j);
        }
        typename T::Point extra[26];
        for (U j=0;j<26;++j) Fill(extra[j],6+j);
        path.Insert(1,extra,2);
        path.Insert(7,extra+2,3);
        path.Insert(5,extra+5,21);
        path.CheckSize(32,40);
        U order[]={0,6,7,1,2,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,3,4,8,9,10,5};
        for (U j=0;j<32;++j) {
            typename T::Point point;
            Fill(point,order[j]);
            Require(!std::memcmp(&path.At(j),&point,28));
        }
        path.Erase(3,13);
        path.CheckSize(22,40);
        for (U j=3;j<22;++j) {
            typename T::Point point;
            Fill(point,order[j+10]);
            Require(!std::memcmp(&path.At(j),&point,28));
        }
        U signaling=0x7f812345u;
        std::memcpy(&extra[0].mVelocity.z,&signaling,4);
        std::memcpy(&path.At(0).mPosition.y,&signaling,4);
        std::memcpy(&path.At(7).mPosition.x,&signaling,4);
        path.Insert(4,extra,1);
        auto bits=[](const float& v) {
            U value;
            std::memcpy(&value,&v,4);
            return value;
        };
        Require(bits(path.At(0).mPosition.y)==signaling && bits(path.At(4).mVelocity.z)==0x7fc12345u &&
                bits(path.At(8).mPosition.x)==0x7fc12345u);
        path.Resize(47);
        Require(bits(path.At(0).mPosition.y)==0x7fc12345u);
        path.Resize(3);
        path.CheckSize(3,47);
        FillTail(path);
        auto saved=path.mContinue;
        path.Reset();
        path.CheckSize(0,20);
        Require(!path.mUnknown240 && !path.mUnknown244 && !int(path.mType) &&
                !std::memcmp(&saved,&path.mContinue,40));
        FillTail(path);
        path.Resize(Size());
        path.CheckSize(Size(),Size()>20?Size():20);
        for (U j=0;j<Size();++j) Fill(path.At(j),j);
        Verify(path);
    }
};
} // namespace pathspline
