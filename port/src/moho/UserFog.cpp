#include "UserFog.h"
#include "IntelGrid.h"
#include "SimVectorCount.h"
#include "UserResearch.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
void UserFog::Insert(Sources& grids,std::size_t index,const std::int8_t* source) {
    if (index>grids.size()) throw std::out_of_range("invalid vision source slot");
    if (grids.size()==grids.capacity())
        grids.reserve(SimVectorAppendCapacity<4>(grids.capacity()));
    grids.insert(grids.begin()+index,source);
}

unsigned UserFog::Gather(const UserArmyContext& player,unsigned focus,Sources& grids) {
    const auto before=grids.size();
    for (auto* army:player.armies) {
        if (!army || !army->IsAlly(focus)) continue;
        auto grid=army->mConstant.mGrids[0];
        if (grid) Insert(grids,grids.size(),grid->Cells().data());
    }
    return unsigned(grids.size()-before);
}

void UserFog::Mask(const UserArmyContext& player,unsigned focus,gpg::Rect2i area,
                   int width,int height,std::vector<std::uint8_t>& image) {
    if (width<1 || height<1 || std::size_t(width)*height>image.size()) return;
    auto* row=image.data();
    if (!player.Army(focus)) std::fill_n(row,std::size_t(width)*height,0);
    if (area.x0<=0 && area.y0<=0 && area.x1>=width && area.y1>=height) return;
    // A partial playable rectangle always leaves an opaque pixel at
    // each horizontal edge, even when only the vertical bounds changed.
    int left=std::clamp(area.x0,1,width);
    int right=std::clamp(area.x1,0,width-1);
    for (int y=0;y<height;++y,row+=width) {
        if (y<area.y0 || y>=area.y1) std::fill_n(row,width,0xff);
        else {
            std::fill_n(row,left,0xff);
            std::fill(row+right,row+width,0xff);
        }
    }
}

void UserFog::Write(const UserArmy& army,gpg::Rect2i area,unsigned pitch,
                    std::vector<std::uint8_t>& image) {
    auto* player=army.Player();
    const auto& grid=army.mConstant.mGrids[0];
    if (!player || !grid || area.x0>=area.x1 || area.y0>=area.y1) return;
    const auto focus=army.mConstant.mIndex;
    Sources grids;
    if (!Gather(*player,focus,grids)) return;
    const int width=grid->Width();
    if (area.x0<0 || area.y0<0 || area.x1>width/2 || area.y1>grid->Height()/2 ||
        unsigned(area.x1)>pitch || std::size_t(area.y1-1)*pitch+area.x1>image.size()) return;
    // The original assumes the same grid stride for every ally.
    for (auto* ally:player->armies) {
        if (!ally || !ally->IsAlly(focus)) continue;
        const auto& source=ally->mConstant.mGrids[0];
        if (source && (source->Width()!=width || source->Height()/2<area.y1)) return;
    }

    // Only odd input rows are read. The first output row uses a zero
    // previous row even if the requested rectangle starts at a nonzero Y.
    std::vector<std::int8_t> previous(width),current(width);
    for (int y=area.y0;y<area.y1;++y) {
        const auto offset=std::size_t(2*y+1)*width;
        std::copy_n(grids.front()+offset,width,current.begin());
        for (std::size_t i=1;i<grids.size();++i)
            for (int x=0;x<width;++x) current[x]|=grids[i][offset+x];
        for (int x=area.x0;x<area.x1;++x) {
            const auto col=2*x;
            const unsigned hidden=(!current[col])+(!current[col+1])+(!previous[col])+(!previous[col+1]);
            image[std::size_t(y)*pitch+x]=std::uint8_t((hidden*unsigned(intensity))>>2);
        }
        previous.swap(current);
    }
}
} // namespace Moho
