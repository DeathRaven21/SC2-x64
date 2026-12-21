#include "LifeBarLabels.h"
#include "EntityBlueprint.h"
#include "UserUnit.h"
#include <cmath>
#include <limits>

namespace Moho::draw {
namespace {
constexpr float invalid=std::numeric_limits<float>::quiet_NaN();
constexpr Point2 missing{invalid,invalid};

Point2 Origin(const LifeBarLabel& label,Point2 anchor,const char* text) {
    const float half=label.font.Width(text)*.5f;
    if (!HasLabelPoint(anchor)) {
        auto size=label.camera.size;
        anchor=label.camera.Project(label.position,{0,size.y,size.x,0});
        anchor.y+=label.unit.mBlueprint->mLifeBarOffset;
        anchor.y+=label.settings.style.offset;
    }
    return {std::floor(anchor.x-half),std::floor(anchor.y+label.font.Height())};
}

void Shadow(LifeBarFont& font,Point2 p,const char* text,unsigned color) {
    font.Text({p.x+1,p.y+1},text,0xff000000u);
    font.Text(p,text,color);
}
} // namespace

bool HasLabelPoint(Point2 p) { return !std::isnan(p.x) && !std::isnan(p.y); }

Point2 LifeBarLabel::CustomName(Point2 anchor) const {
    const auto& names=unit.mUnitVariable.mUnknown78;
    if (hidden || !settings.names || (names[0].empty() && names[1].empty())) return missing;
    if (!font.Acquire(settings.fontSize,settings.fontFace.c_str())) return missing;
    // Even the fallback label is positioned using the primary string's width.
    auto p=Origin(*this,anchor,names[0].c_str());
    if (!names[0].empty()) Shadow(font,p,names[0].c_str(),settings.nameColor);
    else font.Text(p,names[1].c_str(),0xffffaa00u);
    return p;
}

Point2 LifeBarLabel::GroupNames(Point2 anchor) const {
    if (hidden || !settings.groups || unit.mSelectionSets.empty()) return missing;
    if (!font.Acquire(settings.fontSize,settings.fontFace.c_str())) return missing;
    std::string text;
    for (const auto& group:unit.mSelectionSets) {
        text+=group;
        text+=' ';
    }
    auto p=Origin(*this,anchor,text.c_str());
    Shadow(font,p,text.c_str(),settings.groupColor);
    return p;
}
} // namespace Moho::draw
