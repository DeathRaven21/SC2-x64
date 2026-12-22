#include "BackgroundTask.h"
#include "MapProps.h"
#include "gpg/Stream.h"
#include "mappropstream_fixture.h"
#include <stdexcept>

namespace mappropstream {
using namespace Moho;
struct Stream final : gpg::Stream {
    Pipe& pipe;
    explicit Stream(Pipe& p) : pipe(p) {
        mReadStart=mReadPos=mWriteStart=mWritePos=p.bytes.data();
        mReadEnd=mWriteEnd=p.bytes.data()+p.left;
    }
    unsigned VirtRead(char* out,unsigned n) override {
        pipe.Transfer(mReadPos,mReadEnd,n,out,mReadPos);
        return n;
    }
    bool VirtWrite(const char* in,unsigned n) override {
        pipe.Transfer(mWritePos,mWriteEnd,n,mWritePos,in);
        return true;
    }
};

struct Native {
    std::vector<SimInitialProp> props;
    CBackgroundTaskControl task;
    Native() {
        Pipe invalid(Bytes{0,0,0,4},4);
        Stream stream(invalid);
        try {
            ReadMapProps(stream,props,task);
            Check(false);
        } catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long" && props.empty());
        }
        gpg::Stream empty;
        Check(!ReadMapProps(empty,props,task));
        // A filtered record still advances the background control.
        SBackgroundTaskState state("props",{},nullptr);
        state.mAbort=true;
        CBackgroundTaskControl cancel{&state};
        Pipe filtered(Generate(1),~0u);
        Stream input(filtered);
        WLD_IgnorePropsWhenLoading=4;
        try {
            ReadMapProps(input,props,cancel);
            Check(false);
        } catch (const XBackgroundTaskAborted&) {
            Check(input.mReadPos>input.mReadStart+4 && input.mReadPos<input.mReadEnd);
        }
        WLD_IgnorePropsWhenLoading=0;
    }
    ~Native() { WLD_IgnorePropsWhenLoading=0; }
    static void Print(const SimInitialProp& item) {
        Prop(item.name.c_str(),&item.transform,item.scale,item.flag);
    }
    void RoundTrip(int mode,Pipe& input,Pipe& output) {
        WLD_IgnorePropsWhenLoading=mode;
        Stream in(input),out(output);
        Check(ReadMapProps(in,props,task));
        input.Finish(in.mReadPos,false);
        Emit(U(props.size()));
        for (U j=0;j<props.size();++j) {
            Print(props[j]);
            props[j].scale=float(j)*.25f;
            props[j].flag=false;
        }
        Check(WriteMapProps(out,props));
        output.Finish(out.mWritePos,true);
    }
    void Transfer(U i) {
        SimInitialProp original;
        original.name=i&1 ? "/props/large/tree_prop.bp":"Rock";
        const auto data=Pattern(i);
        std::memcpy(&original.transform,data.data(),28);
        std::memcpy(&original.scale,&data.back(),4);
        original.flag=(i&2)!=0;
        std::vector<SimInitialProp> first;
        first.reserve(5);
        for (unsigned j=0;j<3;++j) first.emplace_back(original);
        first.insert(first.end(),2,original);
        std::vector<SimInitialProp> elements=first;
        elements.insert(elements.end(),first.begin(),first.end());
        for (U j=0;j<elements.size();++j) {
            Print(elements[j]);
            elements[j].scale=float(j);
        }
        std::fill_n(elements.begin()+4,2,original);
        std::copy_backward(elements.begin(),elements.begin()+7,elements.end());
        for (auto& item:elements) Print(item);
        Check(std::memcmp(&original.transform,data.data(),28)==0);
    }
};
} // namespace mappropstream

int main(int argc,char** argv) { return mappropstream::Run<mappropstream::Native>(argc,argv); }
