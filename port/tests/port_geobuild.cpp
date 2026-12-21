#include "geobuild_fixture.h"
#include "../src/moho/GeometreeBuild.h"
#include "gpg/Log.h"
#include <stdexcept>

namespace geobuild {
using namespace Moho::draw;

struct Capture : gpg::LogTarget {
    void OnMessage(int category,const std::string& message,const std::vector<std::string>&,int) override {
        if (category!=1) std::abort();
        Warning(message.c_str());
    }
};

void Test(const Case& c) {
    auto p=c.vertices.data();
    auto n=c.vertices.size();
    for (unsigned mode=0;mode<9;++mode) {
        GeometreeSplit split(c.box,mode);
        Print(split.left);
        Print(split.right);
        std::printf("%u ",split.Imbalance(p,n,c.indices));
    }
    std::puts("");
    Geometree tree(c.render,c.collision,c.diagonal);
    std::vector<Index> out(c.prefix,~0u);
    bool ok=BuildGeometree(tree,p,n,c.indices.data(),c.indices.size(),out);
    Trace(tree,ok,out.begin(),out.end());
}

void CheckInvalid() {
    Geometree tree(10,4,50);
    std::vector<Index> out;
    Vector3 p[2]{};
    Index corners[]{0,1,2};
    try {
        BuildGeometree(tree,p,2,corners,3,out);
        std::abort();
    } catch (const std::out_of_range&) {}
    try {
        BuildGeometree(tree,p,2,nullptr,3,out);
        std::abort();
    } catch (const std::invalid_argument&) {}
}
} // namespace geobuild

int main(int argc,char** argv) {
    geobuild::Capture capture;
    gpg::GetLogBuffer()->AddTarget(&capture);
    geobuild::CheckInvalid();
    return geobuild::Run(argc,argv);
}
