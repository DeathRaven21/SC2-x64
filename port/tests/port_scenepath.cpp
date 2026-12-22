#include "../src/moho/UIScenePath.h"
#include "scenepath_fixture.h"

namespace scenepath {
struct Native {
    std::string WindowSuffix() { return Moho::ui::SceneWindowSuffix(); }
    std::string Make(Case t,const char* name,const char* suffix) {
        return Moho::ui::ScenePath(name,suffix,t.Controller(),t.Width(),t.Height(),
                                  [&](const char* path){ return t.Exists(path); });
    }
};
} // namespace scenepath
int main(int argc,char** argv) { return scenepath::Run<scenepath::Native>(argc,argv); }