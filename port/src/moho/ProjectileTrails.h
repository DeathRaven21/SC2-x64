#pragma once
#include "ProjectileConsole.h"
#include "StrategicIcons.h"
#include "gpg/fastvector.h"
#include <map>

namespace Moho {
class UserFrameReceiver;
namespace draw {

struct ProjectileIndicatorTarget {
    virtual ~ProjectileIndicatorTarget()=default;
    virtual PrimitiveBatch& Queue()=0;
    virtual void Select(const char* name)=0;
    virtual IconTexture File(const char* name)=0;
    virtual IconTexture Solid(unsigned color)=0;
    virtual void Bind(const IconTexture& texture)=0;
};

struct Point2;
Point2 ProjectilePosition(const Camera&,gpg::Vector3);
void BeginProjectileIndicators(ProjectileIndicatorTarget&,const Camera&);

class ProjectileTrails {
public:
    struct Trail {
        bool active=true;
        gpg::fastvector_n<gpg::Vector3,256> samples;
        int counter=0;
        gpg::Vector3 current{};
        bool visible=true;
    };
    using Tracks=std::map<unsigned,Trail>;
    const Tracks& Items() const { return tracks; }

    unsigned Draw(ProjectileIndicatorTarget&,UserFrameReceiver&,const Camera&,float fraction,
                  const ProjectileIndicatorSettings& settings=defaultProjectileIndicators); // 0xa642c0
private:
    Tracks tracks;
    void Update(unsigned id,gpg::Vector3 position,bool visible,int interval);
};
} // namespace draw
} // namespace Moho
