#include "GameApplicationPlatform.h"
#include "CommandLine.h"
#include <algorithm>
#include "gameapplicationplatform_fixture.h"

namespace appplatform {
struct Native {
    Moho::GameApplicationPlatform host;
    Native() {
        host.ApplyKeys(false);
        host.ApplyKeys(true);
        const char* argv[]{"fixture","/mediacenter"};
        Check(!host.ReturnToMediaCenter(Moho::CommandLine(2,argv)));
        host.apply=Keys;
        host.metric=Metric;
        host.expand=Expand;
        host.attributes=Attributes;
        host.open=Open;
    }
    void Apply(const U* saved,bool restore) {
        if (!restore) {
            std::copy_n(saved,2,host.sticky.begin());
            std::copy_n(saved+2,2,host.toggle.begin());
            std::copy_n(saved+4,6,host.filter.begin());
        }
        host.ApplyKeys(restore);
        Check(std::equal(host.sticky.begin(),host.sticky.end(),saved));
        Check(std::equal(host.toggle.begin(),host.toggle.end(),saved+2));
        Check(std::equal(host.filter.begin(),host.filter.end(),saved+4));
    }
    bool Return(int n,const char* const* args) {
        return host.ReturnToMediaCenter(Moho::CommandLine(n,args));
    }
};
} // namespace appplatform

int main(int argc,char** argv) { return appplatform::Run<appplatform::Native>(argc,argv); }
