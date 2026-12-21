#include "../src/moho/ScrBreakpoints.h"
#include "scrprefs_fixture.h"

namespace scrprefs {
using namespace Moho;
struct Options final : ScrBreakpointPreferences {
    Values ReadList(const std::string& key,const Values& fallback) override {
        Read(key);
        Check(fallback.empty());
        return values;
    }
    void WriteList(const std::string& key,const Values& items) override { Write(key,items); }
    bool HasFile() const override { return hasFile; }
    void Save() override { Saved(); }
};
static Options options;
static ScrBreakpoints points(options);
static std::vector<ScrBreakpoint> out;
static void Start() {}
static void Finish() {}
static void Act(U op,const std::string& path,int line,bool enable) {
    ScrBreakpoint p(path,line);
    p.mEnabled=enable;
    switch (op) {
        case 0: points.Add(p); break;
        case 1: points.Remove(p); break;
        case 2: points.Enable(p,enable); break;
        case 3: points.EnableAll(enable); break;
        case 5: points.Clear(); break;
        case 6: points.Load(); break;
        case 7: points.Save(); break;
    }
    std::printf(" %u %d",U(points.Size()),int(points.AnyEnabled()));
}
static void Show(const std::string& path) {
    points.ForSource(path,out);
    std::printf(" %u",U(out.size()));
    for (auto& p:out) std::printf("|%s",p.Format().c_str());
}
} // namespace scrprefs
int main(int argc,char** argv) {
    return scrprefs::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
