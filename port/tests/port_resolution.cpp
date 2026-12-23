#include "Resolution.h"
#include "resolution_fixture.h"
#include <memory>

namespace resolution {
struct Native {
    Moho::Resolution data;
    explicit Native(const std::string& value):data(value) {}
    Native(U w,U h,U hz):data(gpg::gal::DisplayMode{w,h,hz}) {}
    void Parse(const std::string& value) { data.Parse(value); }
    void Print() const {
        auto mode=data.mode;
        std::printf(" %u,%u,%u %s %s",mode.width,mode.height,mode.refresh,
                    data.Label().c_str(),data.Value().c_str());
    }
    static void Release(U n) {
        if (n&1) {
            auto item=std::make_unique<Moho::Resolution>();
            Check(!item->mode.width && !item->mode.height && !item->mode.refresh);
        }
    }
};
} // namespace resolution

int main(int argc,char** argv) {
    return resolution::Run<resolution::Native>(argc,argv);
}
