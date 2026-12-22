#include "UISceneMenu.h"
#include "SimVectorCount.h"
#include "gpg/Bdf.h"
#include <cstring>

namespace Moho::ui {
namespace {
unsigned Read(const std::uint8_t* p) {
    unsigned n;
    std::memcpy(&n,p,4);
    return n;
}
std::vector<Control*> Snapshot(const Control& item) {                           // 0xb1dcb0
    SimVectorCount<4>(item.children.size());
    return item.children;
}
void Move(Control& item,unsigned x,unsigned y) {
    const auto r=item.rect;
    item.SetRect({int(x),int(y),int(x+r.x1-r.x0),int(y+r.y1-r.y0)},true);
}
} // namespace

SceneMenu::SceneMenu(const std::uint8_t* p)
    : mode(int(Read(p+108))),spacing(int(Read(p+112))),indent(int(Read(p+116))),
      nestedSpacing(int(Read(p+120))),trailing(int(Read(p+124))) {}

std::optional<SceneMenu> SceneMenu::Find(const gpg::Bdf& file,const Element& menu) {
    if (menu.kind!=Kind::Menu || file.Count()!=1 || file.Size(0)<152) return {};
    const auto* first=file.Data(0);
    const auto* end=first+file.Size(0);
    const unsigned count=Read(first+136);
    if (!count) return {};
    const auto* p=file.Resolve(0,140);
    if (!p || p<first || p>end || count>std::size_t(end-p)/128) return {};
    for (unsigned i=0;i<count;++i,p+=128)
        if (Read(p+28)==menu.id) return SceneMenu(p);
    return {};
}

void SceneMenu::Initialize(Element& menu) const {
    menu.skipHit=true;
    Collapse(menu);
}

void SceneMenu::Expand(Element& menu,Element* item) const {
    if (mode) return;
    unsigned y=menu.rect.y0;
    for (auto* row:Snapshot(menu)) {
        Move(*row,menu.rect.x0,y);
        y+=unsigned(row->rect.y1)-row->rect.y0+spacing;
        for (auto* child:Snapshot(*row)) {
            if (static_cast<Element*>(child)->kind!=Kind::Button) continue;
            if (row==item) {
                Move(*child,unsigned(menu.rect.x0)+indent,y);
                y+=unsigned(child->rect.y1)-child->rect.y0+nestedSpacing;
            }
            child->SetVisible(row==item);
        }
        // This correction is also applied to an expanded row with no buttons.
        if (row==item) y+=unsigned(trailing)-nestedSpacing;
    }
}
} // namespace Moho::ui