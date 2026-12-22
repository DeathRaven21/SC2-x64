#include "specialdirs_native.h"
#include "specialfiles_fixture.h"
#include "../src/moho/SpecialFileLua.h"
#include "gpg/Str.h"
#include "gpg/Log.h"

namespace specialfiles {
using namespace Moho;
struct Search : SpecialFileSearch {
    SearchData data;
    void Load(U h,Entry& out) {
        auto& m=data.Current(h);
        out={m.directory,m.name};
    }
    Handle First(const wchar_t* pattern,Entry& out) override {
        U h=data.Begin(pattern);
        if (h==~0u) return invalid;
        Load(h,out);
        return h;
    }
    bool Next(Handle h,Entry& out) override {
        if (!data.Advance(U(h))) return false;
        Load(U(h),out);
        return true;
    }
    unsigned LastError() override { return data.Error(); }
    void Close(Handle h) override { data.End(U(h)); }
};
static bool Info(const char* name,DiskFileInfo& out) {
    std::putchar('I');
    Wide(gpg::STR_Utf8ToWide(name).c_str());
    out={run&3,Size(),Time()};
    return run%5!=0;
}
static std::array<U,7> Local(std::uint64_t t) { Check(t==Time());return Date(); }
static bool Duplicate(const wchar_t* from,const wchar_t* to,bool fail,std::string& out) {
    out=error;
    return Copy(from,to,fail);
}
struct Native : specialdirs::Environment {
    struct Log final : gpg::LogTarget {
        void OnMessage(int kind,const std::string& text,const std::vector<std::string>&,int) override {
            Check(kind==1);
            std::printf("L[%s]",text.c_str());
        }
    } log;
    Search search;
    SpecialFileServices files{paths,search,Info,Local,Remove,Duplicate};
    LuaInitGroups groups;
    SpecialFileBindings forms{groups,files};
    Native() {
        gpg::GetLogBuffer()->AddTarget(&log);
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(state.Get());
    }
    std::string Run(const std::string& code) {
        auto* L=state.Get();
        if (run==1) RegisterSpecialFileLua(L,files);
        Check(!state.Run(code.c_str(),"@fixture") && !search.data.opened && !lua_gettop(L));
        lua_getglobal(L,"result");
        auto text=std::string(lua_tostring(L,-1));
        lua_pop(L,1);
        return text;
    }
};
} // namespace specialfiles
int main(int argc,char** argv) { return specialfiles::Cases<specialfiles::Native>(argc,argv); }