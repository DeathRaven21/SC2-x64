#include "anipose.h"
#include "console.h"
#include "../skeletoninfo_fixture.h"

namespace skeletoninfo {
using bvser32::Word;
static void __cdecl Capture(const char* fmt,...) {
    char text[512]{};
    va_list args;
    va_start(args,fmt);
    _vsnprintf(text,sizeof(text)-1,fmt,args);
    va_end(args);
    Log(text);
}
struct Original {
    Original() {
        Call(0x108ade0);
        auto* cmd=console32::FindCommand(command);
        Check(cmd);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    ~Original() {
        Call(0x10bc7c0);
        Check(!console32::FindCommand(command));
    }
    void Sort(std::vector<U>& keys,int budget) {
        U first=P(keys.data());
        Call(0xa36020,{},{first,first+4*U(keys.size()),U(budget)});
    }
    void Invoke(Plan p) {
        scm32::Resource primary,alternate;
        Check(primary.Load("primary"));
        scmtest::Generate(p.i+137);
        Check(alternate.Load("alternate"));
        {
            pose32::Pose pose(primary,1.f);
            for (U j=0;j<pose32::Count(pose.p);++j) {
                U& flags=Word(pose32::Bone(pose.p,j)+0x60);
                flags=(flags&~2u)|(p.Visible(j)?2:0);
            }
            U view[0x550/4]{},users[3][0x200/4]{},visual[0x40/4]{},model[0x100/4]{};
            U lods[4][0x30/4]{},levels[4]{},blueprint[10]{};
            console32::TempText label(p.Name());
            std::memcpy(blueprint+2,&label,sizeof(label));
            model[0x20/4]=P(visual);
            model[0xe0/4]=pose.p;
            visual[0x30/4]=P(levels);
            visual[0x34/4]=P(levels+p.Lods());
            for (U j=0;j<p.Lods();++j) {
                if (p.Level(j)) levels[j]=P(lods[j]);
                if (p.Level(j)>=2) {
                    auto& source=p.Level(j)==2?primary:alternate;
                    lods[j][0x24/4]=source.mesh;
                    lods[j][0x28/4]=P(source.handle.control);
                }
            }
            Word(0x18ca63c)=p.Session()?P(view):0;
            U selected=P(view)+0x4cc;
            Call(0x9c5d40,{0,0,0,0,selected});
            for (U j=0;j<3;++j) {
                U out[3]{};
                users[j][0x2c/4]=p.Model()?P(model):0;
                users[j][0x1ac/4]=P(blueprint);
                if (p.Select(j)) Call(0x9c5d70,{0,0,0,0,P(out)},{selected,P(users[j])});
            }
            if (p.Expired()) while (U link=users[2][2]) {
                users[2][2]=Word(link+4);
                Word(link)=Word(link+4)=0;
            }
            console32::ExecuteCommand("dbg_DumpSkeletonInfo ignored");
            std::printf(" live %u",Word(selected+8));
            Call(0x9c5e30,{selected});
            Word(0x18ca63c)=0;
            Check(primary.handle.control->strong==2 && alternate.handle.control->strong==1);
        }
        primary.Drop();
        alternate.Drop();
    }
};
} // namespace skeletoninfo
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    scm32::Prepare();
    console32::SetupCommands();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skeletoninfo::Capture));
    int result=skeletoninfo::Run<skeletoninfo::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
