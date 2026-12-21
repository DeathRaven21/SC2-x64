#include "../src/moho/CameraShake.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/SimFrame.h"
#include "camerashake_fixture.h"
namespace tremor {
using namespace Moho;
static SharedRandom stream(1597283321,0x461211u);
struct State {
    CameraShakeState shake;
    void SetEnabled(bool value) { shake.Enable(value); }
    void Start(const Event& item) {
        SimFrame event;
        event.mCameraShakes.push_back({item.where,item.radius,item.maximum,item.minimum,item.duration});
        shake.Apply(event);
    }
    void Advance(float seconds) { shake.Advance(seconds); }
    void Read(Vector3 focus) {
        Print(shake.Source()); Print(shake.Elapsed()); Print(shake.Sign());
        Print(shake.Strength(focus));
        Print(shake.Offset(focus,&stream));
    }
    void End() { Print(stream.Next()); }
};
} // namespace tremor
int main(int argc,char** argv) { return tremor::Run<tremor::State>(argc,argv); }
