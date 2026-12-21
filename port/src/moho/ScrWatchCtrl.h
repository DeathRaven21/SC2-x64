#pragma once
#include "ScrWatch.h"
#include <array>
#include <cstdint>
#include <map>

namespace Moho {

class ScrWatchCtrl;
struct ScrWatchHost {
    using Item=std::uintptr_t;
    virtual ~ScrWatchHost()=default;
    virtual void CreateTree(ScrWatchCtrl&,int id,std::uint32_t style,const wchar_t* name)=0;
    virtual void AddColumn(const wchar_t* label,int width,int alignment)=0;
    virtual Item AddRoot(const wchar_t* label)=0;
    virtual void BindActivation(int id)=0;
    virtual void DeleteChildren(Item parent)=0;
    virtual Item Append(Item parent,const std::wstring& label)=0;
    virtual void SetText(Item,int column,const std::wstring& value)=0;
    virtual void SortChildren(Item parent)=0;
    virtual bool HasChildren(Item) const=0;
    virtual bool Expanded(Item) const=0;
    virtual void Expand(Item)=0;
    virtual void Collapse(Item)=0;
    virtual void DestroyTree()=0;
};

// Each displayed row holds a copy of its LuaObject. Call Clear before
// closing a VM whose values are still visible in a debugger tree.
class ScrWatchCtrl {
public:
    using Item=ScrWatchHost::Item;
    ScrWatchCtrl(ScrWatchHost&,int id,const std::array<int,3>& widths);          // 0x50eac0
    ~ScrWatchCtrl();
    ScrWatchCtrl(const ScrWatchCtrl&)=delete;
    ScrWatchCtrl& operator=(const ScrWatchCtrl&)=delete;
    void Refresh(const std::vector<ScrWatch>&);                                  // 0x50ecf0
    void Clear();                                                                // 0x50ed40
    void Activate(Item);                                                         // 0x50ee60
    static std::string Type(const ScrWatch&);                                    // 0x50e680
    static std::string Value(const ScrWatch&);                                   // 0x50e6e0
    static std::string Key(const LuaObject&);                                    // 0x50ed50
private:
    void Append(Item parent,const ScrWatch&);                                    // 0x50eff0
    ScrWatchHost& mHost;
    Item mRoot;
    std::map<Item,ScrWatch> mRows;
};

} // namespace Moho
