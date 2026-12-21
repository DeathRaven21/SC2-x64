#include "disk_fixture.h"
#include <direct.h>

namespace do_script {
using namespace disk_fixture;
struct Path { const char* name; const char* prefix; };
static const Path mounts[]={{"base","/"},{"global","/hook"},{"first","/mods/first/hook"},
    {"shadow","/mods/first/shadow"},{"overlay","/mods/second/overlay"},
    {"replacement","/mods/second/replace"},{"source","/uncompiled"},
    {"extra","/uncompiled/hook"},{"fx","/effects"},{"fx_hook","/hook/effects"}};

static int Run(int n) {
    const std::string root="tmp_doscript";
    Expect(!_mkdir(root.c_str()));
    std::vector<std::string> files,dirs;
    auto save=[&](const char* path,const std::string& text) {
        files.push_back(root+"/"+path);
        Save(files.back().c_str(),Bytes(text.begin(),text.end()));
    };
    Begin();
    for (auto& mount:mounts) {
        dirs.push_back(root+"/"+mount.name);
        Expect(!_mkdir(dirs.back().c_str()));
        Mount(dirs.back().c_str(),mount.prefix,true);
    }

    const std::string main="local mark='B' trace=trace..mark -- needs a line break";
    const std::string hook="trace=trace..(mark or '-')..'H'\n";
    save("base/main.lua",main);
    save("global/main.lua",hook);
    save("first/main.lua","trace=trace..'F'");
    save("shadow/main.lua","trace=trace..'S'");
    save("overlay/main.lua","trace=trace..'O'\n");
    save("replacement/main.lua","trace=trace..'R'");
    save("base/source.lua",main);
    save("global/source.lua",hook);
    save("source/source.lua","trace=trace..'U'");
    save("extra/source.lua","trace=trace..'V'");
    save("base/mixed.lua",main);
    save("global/mixed.lua",hook);
    save("source/mixed.lua","trace=trace..'U'");
    save("base/single.lua",main);
    save("source/single.lua","trace=trace..'U'");
    save("global/only.lua",hook);
    save("base/empty.lua","");
    save("global/empty.lua",hook);
    save("base/bad.lua","local invalid={");
    save("base/runtime.lua","error('synthetic runtime')");
    save("base/bom.lua",std::string("\xef\xbb\xbf")+main);
    save("fx/state_presets.lua",
        "local ref=37 Presets={SamplerStates={Main={UWrap='clamp',MagFilter='point'}},"
        "RenderStates={Main={ZWrite=false,SrcBlend='srcalpha'}}} -- synthetic");
    save("fx_hook/state_presets.lua",
        "Presets.RenderStates.Main.AlphaRef=ref Presets.SamplerStates.Main.MipBias=0.5");
    files.push_back(root+"/pack.scd");
    Save(files.back().c_str(),Archive("zip.lua",Bytes(main.begin(),main.end())));
    Mount(files.back().c_str(),"/",false);
    Shader("/effects/state_presets.lua");
    std::puts("");

    Eval("local a=pcall(doscript) local b=pcall(doscript,'/missing.lua',false) "
         "local c=pcall(doscriptConditional,false) local d=pcall(doscriptConditional,42) "
         "local e,h=pcall(doscript,'/runtime.lua') local f,g=pcall(doscriptConditional,'/runtime.lua') "
         "result=tostring(a)..'|'..tostring(b)..'|'..tostring(c)..'|'..tostring(d)..'|'.."
         "tostring(e)..'|'..type(h)..'|'..tostring(f)..'|'..type(g)");
    std::printf("errors[%s]\n",Result().c_str());
    const char* mods[]={"nil","false","{}","{{location='/mods/first'}}",
        "{{location='/mods/first',hookdir='/absent'}}",
        "{{location='/mods/second',hookdir='/overlay',shadowdir='/replace'}}",
        "{{location='/mods/first'},{location='/mods/second',shadowdir='/replace'}}",
        "{{location='/mods/first',hookdir='/absent'},{location='/mods/second',hookdir='/overlay'}}",
        "{{location=false},{location='/mods/second',shadowdir='/replace'}}",
        "{{location='/mods/first',hookdir=false},false,{location='/mods/second',shadowdir='/replace'}}",
        "{{location=''},{location='/mods/first',hookdir='/absent',shadowdir='/none'}}"};
    const char* names[]={"/main.lua","/source.lua","/mixed.lua","/single.lua","/only.lua",
                         "/empty.lua","/bad.lua","/bom.lua","/zip.lua","/missing.lua"};
    for (int i=0;i<n;++i) {
        auto name=names[(i/11)%10];
        bool env=(i/110+i)%2!=0;
        std::printf("%d:%s[%u]",i,name,unsigned(env));
        Eval((std::string("__active_mods=")+mods[i%11]+" trace='' box={trace=''}").c_str());
        std::printf("D%d",int(Execute(name,env)));
        auto args=std::string("('")+name+"'"+(env?",box":"")+")";
        auto script=std::string("result=trace..'/'..box.trace..'|' ")+
            "local hit=doscriptConditional"+args+" result=result..tostring(hit)..'|'..trace..'/'..box.trace..'|' "+
            "doscript"+args+" result=result..trace..'/'..box.trace";
        Eval(script.c_str());
        std::printf("[%s]\n",Result().c_str());
    }
    End();
    for (auto& path:files) Expect(!std::remove(path.c_str()));
    for (auto& path:dirs) Expect(!_rmdir(path.c_str()));
    Expect(!_rmdir(root.c_str()));
    return 0;
}
} // namespace do_script
#undef Expect
