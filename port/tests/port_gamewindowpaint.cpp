#include "GameWindowPaint.h"
#include "gamewindowpaint_fixture.h"
#include <optional>

namespace windowpaint {
using Moho::GamePaintEvent;
static U object,callback;
static void Inspect(const GamePaintEvent& e) {
    Check(e.ClassInfo()==typeid(GamePaintEvent));
    Check(!e.object || e.object==&object);
    Check(!e.callbackData || e.callbackData==&callback);
    Show(bool(e.referenceData),e.object,e.type,e.timestamp,e.id,e.callbackData,e.flag1C,e.flag1D);
}
struct Native {
    static void Test() {
        std::optional<GamePaintEvent> copy;
        std::unique_ptr<GamePaintEvent> clone;
        std::shared_ptr<void> second;
        U releases=0;
        {
            GamePaintEvent e{int(Id()),int(Type())};
            Inspect(e);
            if (Owners()) {
                e.referenceData=std::shared_ptr<U>(new U{},[&](U* p) {
                    delete p;
                    ++releases;
                });
                if (Owners()==2) second=e.referenceData;
            }
            if (trial&1) e.object=&object;
            e.timestamp=std::int32_t(Stamp());
            if (trial&2) e.callbackData=&callback;
            e.flag1C=trial&4;
            e.flag1D=trial&8;
            Inspect(e);
            copy.emplace(e);
            clone=e.Clone();
            Check(!copy->referenceData && !clone->referenceData && e.referenceData.use_count()==long(Owners()));
            e.type=e.timestamp=e.id=0;
        }
        Check(second.use_count()==int(Owners()==2));
        Inspect(*copy);
        copy.reset();
        Inspect(*clone);
        clone.reset();
        freed=releases;
        second.reset();
        Check(releases==U(Owners()!=0));
    }
};
} // namespace windowpaint

int main(int argc,char** argv) { return windowpaint::Run<windowpaint::Native>(argc,argv); }
