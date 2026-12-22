#include "MovieDummy.h"
#include "moviedummy_fixture.h"

namespace moviedummy {
using namespace Moho;
struct Pump final : MovieAudioPump {
    std::function<void()> tick;
    bool Start(int priority,unsigned delay,std::function<void()> f) override {
        Check(priority==2 && delay==10);
        tick=std::move(f);
        return mode>2;
    }
    void Stop() override { tick={}; }
    ~Pump() override { Check(!tick); }
};
struct Native {
    Pump* pump=new Pump;
    std::unique_ptr<MovieDummy> out=MovieDummy::Create(Clock,std::unique_ptr<MovieAudioPump>(pump));
    bool Ready() const { return bool(out); }
    void Start() { out->Start(); }
    void Stop() { out->Stop(); }
    void Bind(bool active) { out->SetCallback(active?Samples:nullptr,&calls); }
    void Reset() { out->Reset(); }
    void SetRate(U n) { out->SetRate(n); }
    void Tick() { pump->tick(); }
};
} // namespace moviedummy
int main(int argc,char** argv) { return moviedummy::Run<moviedummy::Native>(argc,argv); }
