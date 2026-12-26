#include "STIMap.h"
#include "Disk.h"
#include "DiskBdf.h"
#include "HeightMap.h"
#include "MapCollision.h"
#include "Path.h"
#include "LuaObject.h"
#include "gpg/Bdf.h"
#include <algorithm>
#include <cstring>

namespace Moho {

STIMap::STIMap(const HeightMap& heights)
    : mHeights(&heights),mPlayable{0,0,Width(),Height()},
      mCells(std::size_t(Width())*Height(),1) {}

STIMap::STIMap(int width,int height)
    : mOwned(std::make_shared<HeightMap>(width,height)),mHeights(mOwned.get()),
      mPlayable{0,0,width,height},mCells(std::size_t(width)*height,1) {}

STIMap::~STIMap()=default;

std::size_t STIMap::TypeCount() const { return mTypes.size(); }

// A fresh simulation copy owns a new height field. Ranges, approximation
// errors, playable limits and Lua terrain registrations are rebuilt separately.
STIMap::STIMap(const STIMap& other)
    : mOwned(std::make_shared<HeightMap>(other.Width(),other.Height())),
      mHeights(mOwned.get()),mPlayable{0,0,other.Width(),other.Height()},
      mCells(other.mCells),mWater(other.mWater),mWaterElevation(other.mWaterElevation),
      mLevels(other.mLevels),mGeometry(other.mGeometry),mMapName(other.mMapName) {
    const auto& src=other.Heights();
    std::copy_n(src.Data(),std::size_t(src.Width())*src.Height(),mOwned->Data());
}

bool STIMap::SetPlayableArea(gpg::Rect2i area) const {
    area.x0=std::clamp(area.x0,0,Width());
    area.y0=std::clamp(area.y0,0,Height());
    area.x1=std::clamp(area.x1,0,Width());
    area.y1=std::clamp(area.y1,0,Height());
    if (area.x1<=area.x0 || area.y1<=area.y0) return false;
    mPlayable=area;
    return true;
}

bool STIMap::Contains(int x,int z) const {
    return unsigned(x)<unsigned(Width()) && unsigned(z)<unsigned(Height());
}

std::uint8_t STIMap::TerrainType(int x,int z) const {
    return Contains(x,z) ? mCells[std::size_t(z)*Width()+x] : 1;
}

void STIMap::SetTerrainType(int x,int z,std::uint8_t type) const {
    if (Contains(x,z)) mCells[std::size_t(z)*Width()+x]=type;
}

void STIMap::SetTerrainTypeRect(gpg::Rect2i r,std::uint8_t type) const {
    const auto width=Width();
    r.x0=std::max(r.x0,0);
    r.y0=std::max(r.y0,0);
    r.x1=std::min(r.x1,width);
    r.y1=std::min(r.y1,Height());
    if (r.x0>=r.x1) return;
    for (int z=r.y0;z<r.y1;++z) {
        auto row=mCells.begin()+std::size_t(z)*width;
        std::fill(row+r.x0,row+r.x1,type);
    }
}

bool STIMap::IsBlocking(int x,int z) const {
    return !Contains(x,z) || mBlocking[TerrainType(x,z)];
}

namespace {
// Read little-endian v7 BDF storage without assuming alignment or replacing
// serialized 32-bit offsets by native pointers.
std::uint32_t Word(const std::uint8_t* src,unsigned offset) {
    std::uint32_t v;
    std::memcpy(&v,src+offset,sizeof v);
    return v;
}
std::string TerrainPath(CVirtualFileSystem& fs,const char* mapName,const char* suffix) {
    auto name=PATH_ChangeExtension(mapName,suffix)+".bdf";
    return fs.Resolve(name.c_str());
}

const std::uint8_t* Array(const gpg::Bdf& file,unsigned offset,std::size_t length) {
    auto ptr=file.Resolve(0,offset);
    if (!ptr || length>file.Size(0)) return nullptr;
    auto start=std::uintptr_t(file.Data(0));
    auto address=std::uintptr_t(ptr);
    return address>=start && address-start<=file.Size(0)-length ? ptr : nullptr;
}
}

bool STIMap::HasTerrain(const char* mapName) {
    auto* fs=DISK_GetFileSystem();
    return fs && mapName && *mapName && !TerrainPath(*fs,mapName,"hfield").empty() &&
           !TerrainPath(*fs,mapName,"info").empty();
}

// Flight altitude uses the higher of the height field and the collision
// surface. Some maps provide only the height field and water settings.
std::unique_ptr<STIMap> STIMap::LoadTerrain(const char* mapName,gpg::BdfIO* io) {
    auto* fs=DISK_GetFileSystem();
    if (!fs || !mapName || !*mapName) return {};
    BasicBDFLoadInterface disk;
    auto read=[&](gpg::Bdf& file,const char* suffix) {
        auto path=TerrainPath(*fs,mapName,suffix);
        return !path.empty() && DISK_LoadBdf(file,path.c_str())==gpg::Bdf::Ok;
    };
    std::unique_ptr<STIMap> result;
    {
        gpg::Bdf field(io ? *io : disk);
        if (!read(field,"hfield")) return {};
        result=FromHeightField(field);
    }
    if (!result) return {};
    gpg::Bdf info(io ? *io : disk);
    if (!read(info,"info") || !result->ReadWater(info)) return {};
    auto collision=TerrainPath(*fs,mapName,"collision2");
    if (!collision.empty()) {
        gpg::Bdf file(io ? *io : disk);
        if (DISK_LoadBdf(file,collision.c_str())!=gpg::Bdf::Ok ||
            !mapgeometry::ReadCollision(file,result->mGeometry)) return {};
    }
    return result;
}

// Height and cell data transfer in the map loader, 0xa95b30..0xa95c4f.
// Presentation, collision mesh and script initialization are separate steps.
std::unique_ptr<STIMap> STIMap::ReadHeightField(const gpg::Bdf& file) {
    if (!file.Count() || file.Size(0)<20) return {};
    const auto data=file.Data(0);
    const auto version=Word(data,0),width=Word(data,4),height=Word(data,8);
    if ((version!=1 && version!=2) || width<2 || height<2) return {};
    const std::uint64_t samples=std::uint64_t(width)*height;
    if (samples!=Word(data,12) || samples>file.Size(0)/2) return {};
    const auto cells=std::size_t(width-1)*(height-1);
    auto heights=Array(file,16,samples*2);
    if (!heights) return {};
    const std::uint8_t* types=nullptr;
    if (version==2) {
        if (file.Size(0)<28 || cells!=Word(data,20)) return {};
        types=Array(file,24,cells);
        if (!types) return {};
    }
    auto map=std::make_unique<STIMap>(int(width-1),int(height-1));
    std::memcpy(map->mOwned->Data(),heights,samples*2);
    if (types) std::copy_n(types,cells,map->mCells.begin());
    else std::fill(map->mCells.begin(),map->mCells.end(),0);
    return map;
}

std::unique_ptr<STIMap> STIMap::FromHeightField(const gpg::Bdf& file) {
    auto map=ReadHeightField(file);
    if (map) map->mOwned->UpdateRanges(map->mPlayable);
    return map;
}

// 0xa95565..0xa955c7. A dry map can still contain a numeric water level.
bool STIMap::ReadWater(const gpg::Bdf& info) {
    if (!info.Count() || info.Size(0)<0xec) return false;
    mWater=Word(info.Data(0),0x30)!=0;
    std::memcpy(&mWaterElevation,info.Data(0)+0xd8,sizeof(float));
    std::memcpy(mLevels.data(),info.Data(0)+0xdc,sizeof(float)*mLevels.size());
    return true;
}

} // namespace Moho
