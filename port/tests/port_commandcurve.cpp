#include "shape_batch.h"
#include "../src/moho/CommandCurve.h"
#include "commandcurve_fixture.h"

namespace commandcurve {
struct Native : shapes::Session {
    void Draw(Trial& t) {
        Moho::CommandCurve path;
        static_assert(sizeof path==sizeof t.p);
        std::memcpy(&path,t.p,sizeof t.p);
        gpg::Matrix4 basis;
        std::memcpy(basis.row,t.matrix,sizeof t.matrix);
        floats::Print(path.Derivative(basis,t.time));
        path.Draw(*this,t.segments,t.width,t.color,t.start,t.repeat);
        Show(U(mVertices.size()),U(mIndices.size()),mVertices.data(),mIndices.data());
        mVertices.clear();
        mIndices.clear();
    }
};
} // namespace commandcurve
int main(int argc,char** argv) { return commandcurve::Run<commandcurve::Native>(argc,argv); }
