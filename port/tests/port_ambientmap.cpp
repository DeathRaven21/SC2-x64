#include "AmbientSounds.h"
#include "ambientmap_fixture.h"
#include <iterator>

namespace ambientmap {
using namespace Moho;
struct Native {
    detail::AmbientSounds data;
    U Size() const { return U(data.size()); }
    auto At(U n) { return std::next(data.begin(),n); }
    void Insert(U hint,const std::string& key,const std::string& value) {
        SoundHandle sound{nullptr,value};
        auto it=detail::InsertAmbient(data,At(hint),key,sound);
        Check(it->first==key);
        Emit(it->first,it->second.name);
    }
    void Trace() const {
        Print(Size());
        for (const auto& item:data) Emit(item.first,item.second.name);
    }
    void Erase(U first,U last) {
        auto end=At(last);
        Check(data.erase(At(first),end)==end);
    }
    static void Limit() {
        detail::CheckAmbientSize(0x4444442);
        try { detail::CheckAmbientSize(0x4444443); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="map/set<T> too long");
            return;
        }
        std::abort();
    }
};
} // namespace ambientmap
int main(int argc,char** argv) { return ambientmap::Run<ambientmap::Native>(argc,argv); }
