#include "spatialquery.h"
#include "visibility_fixture.h"
#include "../src/moho/Camera.h"

namespace tree {
struct NativeView : NativeQuery {
    void VisibilityChecks(const View& v,U flags,int i) {
        draw::Camera camera;
        auto& f=camera.world;
        f.Reset();
        f.planes.InsertRange(f.planes.mStart,v.planes,v.planes+v.n);
        f.Rebuild();
        for (int j=0;j<3;++j) camera.inverseView.row[2][j]=-v.direction[j];
        camera.scaled=v.span;
        std::printf("%d",i);
        gpg::fastvector_n<void*,2> out;
        auto emit=[&](std::size_t n) {
            Check(n==out.size());
            Digest h;
            Record(h,out);
            std::printf(" %u/%08x",U(n),h.word);
            out.mEnd=out.mStart;
        };
        emit(db.Query(v.limit,out));
        emit(db.Query(flags,f,out));
        emit(db.QueryView(flags,f,v.direction,v.span,nullptr,out));
        emit(db.QueryView(flags,f,v.direction,v.span,&v.limit,out));
        emit(db.QueryView(flags,camera,nullptr,out));
        emit(db.QueryView(flags,camera,&v.limit,out));
        std::puts("");
    }
};
} // namespace tree
int main(int argc,char** argv) {
    return tree::Visibility<tree::NativeView>(argc>1 ? std::atoi(argv[1]) : 4096);
}
