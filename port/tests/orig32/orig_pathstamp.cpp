#include "path_obstacles.h"
#include "../path_obstacles.h"
namespace pathstamp {
struct Original : Cost {
    pathstamp32::Paths<layers> paths;
    Original() {
        for (U j=0;j<layers;++j) paths.grid[j]={width,height,0,0,data[j]};
    }
    bool Add(U pos,U w,U h,const std::vector<B>& stamp,bool direct) {
        return paths.Add(pos,w,h,stamp.empty() ? 0:P(stamp.data()),direct);
    }
    bool Contains(U pos) { return paths.Lookup(pos)!=0; }
    bool Restore(U pos,U layer) { return paths.Restore(pos,layer); }
    void Discard() { paths.Discard(); }
    U Count() const { return paths.Count(); }
    bool Remove(U pos) { return paths.Remove(pos); }
};
} // namespace pathstamp
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    pathstamp32::Prepare();
    return pathstamp::Cases<pathstamp::Original>(argc,argv);
}
