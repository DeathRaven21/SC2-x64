#pragma once

namespace Moho {
// Register construction and fields for the queue, dispatcher and its child.
// The caller owns the simulation, army, database, queue and dispatch roots.
// The stage's thread takes ownership of the active script task.
void RESEARCH_RegisterTaskArchive();
} // namespace Moho
