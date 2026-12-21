#include "scr_source_host.h"

namespace scrtabs {
static Host host;
static Moho::ScrBreakpoints points(host);
static std::unique_ptr<Moho::ScrSourceCtrl> tabs;
static void Start() { tabs=std::make_unique<Moho::ScrSourceCtrl>(host,host,points); }
static void Finish() { tabs.reset(); }
static void Act(U op,const std::string& name,int line) {
    switch (op) {
    case 0: case 1: case 2: case 3: std::printf(" o%d",int(tabs->Open(name)));break;
    case 4: tabs->CloseActive();break;
    case 5: tabs->Close(name);break;
    case 6: tabs->Reload();break;
    case 7: tabs->Find("needle");break;
    case 8: tabs->FindNext("needle");break;
    case 9: tabs->FindPrevious("needle");break;
    case 10: tabs->Goto(line);break;
    case 11: tabs->ClearCurrent();break;
    case 12: tabs->EnableBreakpoints(false);break;
    case 13: tabs->EnableBreakpoints(true);break;
    case 14: tabs->RemoveBreakpoint(name,line);break;
    case 15: tabs->ClearBreakpoints();break;
    default: std::printf(" m%d",int(tabs->SetCurrent(name,line)));break;
    }
}
static void Show() {
    Check(tabs->Count()==size);
    std::printf(" %d/%d:%s",active,size,tabs->SelectedName().c_str());
    for (int i=0;i<size;++i) std::printf(" %d",tabs->At(i)->Current());
}
} // namespace scrtabs
#include "scrtabs_script.inc"
int main(int argc,char** argv) {
    return scrtabs::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
