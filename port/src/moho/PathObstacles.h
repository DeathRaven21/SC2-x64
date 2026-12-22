#pragma once
#include "CommandPath.h"
#include <map>
#include <cstring>

namespace Moho {
class NavigationGroupPlanner;

class PathObstacleEvents {
public:
    virtual ~PathObstacleEvents()=default;
    virtual void AdjustGroups(NavigationGroupPlanner&,SOCellPos center,SOCellPos low,SOCellPos high)=0;
    virtual void AdjustAgents(SOCellPos center,SOCellPos low,SOCellPos high)=0;
};

// Mutable views are provided by the owner of the cost grids. The ordinary
// PathGrid views can remain read-only. Their backing bytes must stay alive
// at fixed addresses until all saved rectangles have been removed.
class PathObstacles {
public:
    struct Layer {
        std::uint16_t width,height;
        std::uint8_t* bytes;
    };
    explicit PathObstacles(std::vector<Layer> layers,PathObstacleEvents* events=nullptr);
    PathObstacles(const PathObstacles&)=delete;
    PathObstacles& operator=(const PathObstacles&)=delete;

    bool Add(SOCellPos,int width,int height,const std::vector<std::uint8_t>& stamp,
             NavigationGroupPlanner* groups=nullptr);                        // 0xb4dc10, 0xb4bef0
    bool Remove(SOCellPos);                                                  // 0xb4c4b0
    bool Covers(SOCellPos origin,SOCellPos cell) const;                        // 0xb4e210
    bool Contains(SOCellPos) const;                                          // 0xb50a20
    bool RestoreLayer(SOCellPos,std::size_t index);                           // 0xb4b860
    void Discard() { mSaved.clear(); }                                       // 0xb4be30
    std::size_t Count() const { return mSaved.size(); }
private:
    struct Snapshot {
        unsigned width,height;
        std::vector<std::vector<std::uint8_t>> old;
    };
    void Restore(SOCellPos,std::size_t,const Snapshot&);
    std::vector<Layer> mLayers;
    std::map<unsigned,Snapshot> mSaved;
    PathObstacleEvents* mEvents;
};

inline void BlockBorder(PathObstacles::Layer layer) {                                // 0xb54e90
    unsigned w=layer.width,h=layer.height;
    if (!w || !h) return;
    std::memset(layer.bytes,0xff,w);
    std::memset(layer.bytes+(h-1)*w,0xff,w);
    for (unsigned z=1;z<h-1;++z)
        layer.bytes[z*w]=layer.bytes[z*w+w-1]=0xff;
}
} // namespace Moho
