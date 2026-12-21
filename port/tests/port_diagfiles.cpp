#include "../src/moho/DiagnosticFiles.h"
#include <cstdio>
#include <cstdlib>
namespace diagfiles { using FileHost=Moho::DiagnosticFileHost; }
#include "diagfiles_script.inc"
namespace diagfiles {
static auto& files=Moho::DiagnosticFiles::Get();
static void Add(const wchar_t* p) { files.Add(p); }
static void SetDirectory(const wchar_t* p) { files.SetDirectory(p); }
static void DxDiag() { files.CollectDxDiag(host); }
static void Log(const char* app,const std::string& text) { files.CollectLog(host,app,text); }
static void Show() {
    WideText(files.Directory().c_str());
    for (const auto& file:files.Files()) WideText(file.c_str());
}
static void Reset() { files=Moho::DiagnosticFiles{}; }
} // namespace diagfiles
int main(int argc,char** argv) { diagfiles::Run(argc>1 ? std::atoi(argv[1]) : 256); }
