// port64_idpool.exe: runs tests/idpool_script.inc against the 64-bit port of Moho::IdPool.
#include "../src/moho/IdPool.h"
#include <cstdlib>

using Moho::BVIntSet;
using Moho::IdPool;
typedef IdPool Pool;
struct SetView;
static SetView View(BVIntSet& s);

static Pool* P_new() { return new IdPool(); }
static void P_delete(Pool* p) { delete p; }
static unsigned P_alloc(Pool* p) { return p->Allocate(); }
static void P_release(Pool* p, unsigned id) { p->Release(id); }
static void P_update(Pool* p) { p->Update(); }
static unsigned P_next(Pool* p) { return p->mNextId; }
static int P_head(Pool* p) { return p->mRecent.mHead; }
static int P_tail(Pool* p) { return p->mRecent.mTail; }
static SetView P_released(Pool* p);
static SetView P_ring(Pool* p, int i);

#include "idpool_script.inc"

static SetView View(BVIntSet& s) { return SetView{s.mFirstWord, static_cast<unsigned>(s.mWords.size()), static_cast<unsigned>(s.mWords.capacity()), s.mWords.mStart}; }
static SetView P_released(Pool* p) { return View(p->mReleased); }
static SetView P_ring(Pool* p, int i) { return View(p->mRecent.Item(i)); }

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 300); }
