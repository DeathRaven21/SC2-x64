#include "Prop.h"
#include "EntityKill.h"

namespace Moho {
void Prop::Kill(Entity* instigator,const char* reason,float overkill) {
    ScopedWeakPtr<Entity> alive(this);
    EntityKillMethod(*this,"OnKilled",instigator,reason,&overkill);             // 0x807ed0, 0x8081e0
    if (alive.Get()) mKilled=true;
}
} // namespace Moho
