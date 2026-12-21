#pragma once
#include "../src/moho/ScrSourceCtrl.h"
#include "../src/moho/Disk.h"
#include "scr_source_fixture.h"
#include <sstream>

namespace scrtabs {
struct File final : Moho::ScrFileHost {
    int selected=-1;
    int CreateList(Moho::ScrFileCtrl&,int,Moho::WindowPoint,Moho::WindowSize,U,const wchar_t*) override {
        return 0;
    }
    void CreateImages(int,int,bool,int) override {}
    void AddImage(const std::wstring&,int) override {}
    void SetImages(int) override {}
    void InsertColumn(int,const wchar_t*,int,int) override {}
    void BindBreakpointToggle(int) override {}
    void DestroyList() override { Release(); }
    void SetItemCount(int n) override { selected=-1;Count(n); }
    int NextItem(int,int,int) override { return selected; }
    void SetItemState(int row,int state,int mask) override {
        selected=row;
        Pick(row,state,mask);
    }
    void EnsureVisible(int row) override { Visible(row); }
    void Refresh(int row) override { scrtabs::Refresh(row); }
    void SetColumnWidth(int,int) override {}
    std::unique_ptr<std::istream> OpenText(const std::string& path) override {
        if (path=="cannot-open") return {};
        return std::make_unique<std::istringstream>(content);
    }
};
struct Host final : Moho::ScrSourceHost,Moho::CVirtualFileSystem,Moho::ScrBreakpointPreferences {
    using Strings=std::vector<std::string>;
    void Reset(const Moho::DiskMappings&,const char*) override {}
    void AddSearchPath(const char*,const std::string&,bool,const char*) override {}
    std::string Resolve(const char* path,Moho::DiskFileInfo*) override {
        return std::string(path)=="missing"?"":path;
    }
    std::string ToVirtual(const char* path) override { return path; }
    bool GetInfo(const char*,Moho::DiskFileInfo*) override { return false; }
    Strings List(const char*,const char*,bool) override { return {}; }
    Strings ListDirectories(const char*) override { return {}; }
    Strings ReadList(const std::string&,const Strings&) override { return {}; }
    void WriteList(const std::string&,const Strings&) override {}
    bool HasFile() const override { return false; }
    void Save() override { std::abort(); }

    void CreateBook(int id,Moho::WindowPoint p,Moho::WindowSize s,U style,const wchar_t* name) override {
        Create(id,p.x,p.y,s.width,s.height,style,name);
    }
    void DestroyBook() override { std::putchar('B'); }
    std::unique_ptr<Moho::ScrFileHost> NewFile() override { return std::make_unique<File>(); }
    void AddPage(Moho::ScrFileHost&,const std::wstring& title,bool select,int image) override {
        Add(title.c_str(),select,image);
    }
    int Selection() const override { return active; }
    void SelectPage(int i) override { Select(i); }
    void RemovePage(int i) override { Remove(i); }
};
} // namespace scrtabs
