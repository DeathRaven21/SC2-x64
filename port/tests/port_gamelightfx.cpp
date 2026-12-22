#include "gamelightfx_native.h"

int main(int argc,char** argv) {
    using namespace gamelightfx;
    {
        // Exceptions during initialization clear enabled and defer close.
        U closes=0;
        {
            Moho::ScriptState vm;
            Moho::GameLightFxHost host;
            host.open=[] { return true; };
            host.initialize=[]()->int { throw 1; };
            host.close=[&] { ++closes; };
            Moho::GameLightFx fx(std::move(host));
            fx.Initialize(vm.Get());
            Check(!fx.Enabled() && !closes);
        }
        Check(closes==1);
    }
    return Run<Native>(argc,argv);
}
