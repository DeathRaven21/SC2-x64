#pragma once

namespace Moho {
// Restore into a fresh builder. Its stage and repair tasks are part of the
// archive graph. The simulation owns its unit and commands. The arm slots
// refer to the bone controller's existing objects and transfer teardown to
// the builder, as in CAiBuilderImpl::~CAiBuilderImpl.
void BUILDER_RegisterReflection();
} // namespace Moho
