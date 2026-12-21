#include "devcaps9_fixture.h"

static void Apply(const DeviceContext& c,const Adapters9& list) {
    Diagnostics messages;
    auto result=QueryDeviceCaps9(&api,&device,list,c,messages,{VertexName,PixelName});
    DumpContext(result);
    DumpContext(c);
    for (const auto& s : messages) std::puts(s.c_str());
}
int main(int argc,char** argv) {
    int result=Run(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
    // The original continues past the adapter array on an excess head. The
    // native guard emits the same diagnostic without that invalid access.
    DeviceContext c;
    c.heads.resize(1);
    Diagnostics messages;
    step=0; recording=false;
    auto extra=QueryDeviceCaps9(&api,&device,{},c,messages,{VertexName,PixelName});
    Check(extra.heads.size()==1 && !messages.empty() &&
          messages[0]=="<LOC GAL0002>Requested display count exceeds those available.");
    return result;
}
