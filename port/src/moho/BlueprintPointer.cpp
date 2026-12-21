#include "BlueprintPointer.h"
#include "EntityCategory.h"

namespace Moho {

gpg::RType* BlueprintPointerType() {
    BLUEPRINT_RegisterReflection();
    return gpg::RPointerType<RBlueprint>::Get();
}

// The base BVSet type computes this name lazily. The category's own type
// overrides the display name with "EntityCategory" at 0x606a30.
const char* EntityCategoryStorageName() {
    ENTITYCATEGORY_RegisterReflection();
    static const std::string name=std::string("BVSet<")+BlueprintPointerType()->GetName()+","+
        gpg::RTYPE_Of<EntityCategoryHelper>()->GetName()+">";
    return name.c_str();
}

} // namespace Moho
