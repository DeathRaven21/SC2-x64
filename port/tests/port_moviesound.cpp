#include "MovieSound.h"
#include "moviesound_fixture.h"

namespace moviesound {
struct Output final : Moho::MovieSoundOutput {
    ~Output() override { Destroy(); }
    void SetRate(U rate) override { Trace('R',rate); }
    void SetCallback(Callback fn,void* user) override { Attach(fn,user); }
    void Start() override { Trace('B',1); }
    void Stop() override { Trace('B',0); }
    void Reset() override { Check(false); }
};
struct Native : Moho::MovieSound {
    Native() : MovieSound([]{ return Create()?std::make_unique<Output>():nullptr; }) {}
    void Query() {
        Trace('S',Status());
        auto time=Time();
        Trace('T',time.count);
        Check(time.frequency==1000);
    }
    void Alternate() { SetAlternateSamples(Sample,&trial); }
};
}
int main(int argc,char** argv) { return moviesound::Run<moviesound::Native>(argc,argv); }
