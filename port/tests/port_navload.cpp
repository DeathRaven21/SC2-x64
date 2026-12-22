#include "navschedule_native.h"
#include "navload_fixture.h"

namespace navload {
struct Native : Manager {
    PathGrid fallback;
    explicit Native(const Scene& d):Manager(d),
        fallback{std::uint16_t(d.w),std::uint16_t(d.h),{},d.costs.data()} {}
    U First() const {
        auto* r=paths.FirstRoute();
        return r?r->Id():0;
    }
    bool Load(U i,bool waves) {
        if (!i) {
            // The original can only reload contiguous IDs. Exercise safe
            // sparse restoration independently, in the fixture directory.
            std::ofstream out("sparse.paths",std::ios::binary);
            out.write("BIN0",5);
            for (U value:{1u,4u,3u,8u,Bits(5.f),0u,0u,0u}) Write(out,value);
            out.close();
            Require(paths.Load("sparse.paths"));
            Require(First()==4 && paths.Order().size()==1 && !paths.Route(1));
            Require(fs::remove("sparse.paths"));
        }
        return paths.Load("input.paths",waves?&fallback:nullptr);
    }
    bool Active(U id) { return paths.HasSolver(id); }
    void Save() { paths.Save("output.paths"); }
};
} // namespace navload
int main(int argc,char** argv) { return navload::Run<navload::Native>(argc,argv); }
