#include "../src/moho/LaunchCommandVector.h"
#include "launchsources_fixture.h"

namespace launchsources {
using namespace Moho;
struct Native {
    LaunchCommandSources v;
    U Size() const { return U(v.size()); }
    void Resize(U n) { ResizeLaunchCommandSources(v,n); }
    void Set(U at,U id) { v[at]={id,Name(id),~id}; }
    void Insert(U at,U count,U source) { InsertLaunchCommandSources(v,at,count,v[source]); }
    void Erase(U first,U last) {
        auto next=EraseLaunchCommandSources(v,first,last);
        Check(next==v.begin()+first);
    }
    void Trace() const {
        Show(Size());Show(U(v.capacity()));
        for (auto& item:v) Source(item.mIndex,item.mName.data(),U(item.mName.size()),item.mId);
    }
    static void Limits() {
        LaunchCommandSources v(1);
        try { InsertLaunchCommandSources(v,0,0xffffffffu/36,v[0]); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long" && v.size()==1);
            return;
        }
        std::abort();
    }
};
} // namespace launchsources

int main(int argc,char** argv) { return launchsources::Cases<launchsources::Native>(argc,argv); }
