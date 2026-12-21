#pragma once

namespace Moho {
// The containing world registers the Sim, blueprints and any externally
// owned entity sets first. Load into a fresh EntityDB with an empty spawn
// service attached to that Sim. The host must outlive the restored objects.
void ENTITYDB_RegisterArchive();
} // namespace Moho
