#pragma once
#include "neural_fixture.h"
#include "simarmy_fixture.h"

namespace neuralser {
using simarmy::Require;
using simarmy::U;
struct Sample {
    U i;
    U Mode() const { return i%6; }
    int Version() const { return Mode()==1 ? int(i/6%5)-1:2; }
    bool Owned() const { return Mode()>=4; }
    bool Fresh() const { return Owned() || (i/6%2); }
    U Inputs() const { return i%43==0 ? 34:1+i*17%9; }
    U Hidden() const { return i%43==0 ? 23:1+i*73%11; }
    U Outputs() const { return 1+i*19%7; }
    U Counter() const { return i*0x157bcd35; }
    U LoadedCounter() const {
        return Version()<2 || Mode()==2 || Mode()==3 ? U(!Fresh()):Counter();
    }
    template<class T> void Train(T& obj,bool after) const {
        floats::Random r{(after?0x9e77e7u:0x324b2fu)+i};
        auto input=neural::Data(r,Inputs()),output=neural::Data(r,Outputs());
        obj.Train(input,output,1+i%3);
    }
    template<class T> void Prepare(T& obj,bool saving) const {
        obj.Init(i+(saving?0x7565:0xa85),Inputs(),Hidden(),Outputs());
        obj.Options(bool(i&8)==saving,bool(i&16)==saving);
        Train(obj,false);
    }
};
} // namespace neuralser