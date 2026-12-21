#include "EntityDB.h"
#include "EntityRuntime.h"
#include "Prop.h"
#include "Sim.h"
#include <climits>
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
using Record=EntityDB::Record;
constexpr unsigned MaxBoundedProps=1000;
bool Lower(const Record& a,const Record& b) {
    return a.first<b.first || (a.first==b.first && a.second<b.second);
}

void Exchange(EntityDB& db,unsigned a,unsigned b) {                           // 0x770070
    std::swap(db.mHeap[a],db.mHeap[b]);
    db.mIndices[db.mHeap[a].handle]=int(a);
    db.mIndices[db.mHeap[b].handle]=int(b);
}

void Promote(EntityDB& db,unsigned i) {                                      // 0x76f260
    // An equal pair moves up on insertion. Removal only moves a strictly
    // lower child up and prefers the left child when both are equal.
    while (i) {
        auto parent=(i-1)/2;
        if (Lower(db.mHeap[parent],db.mHeap[i])) break;
        Exchange(db,parent,i);
        i=parent;
    }
}

void Demote(EntityDB& db,unsigned i,unsigned end) {                            // 0x770130
    while (2*i+1<end) {
        unsigned left=2*i+1,right=left+1;
        unsigned next=Lower(db.mHeap[left],db.mHeap[i]) ? left:i;
        if (right<end && Lower(db.mHeap[right],db.mHeap[next])) next=right;
        if (next==i) break;
        Exchange(db,i,next);
        i=next;
    }
}

void RemoveAt(EntityDB& db,unsigned i) {                                     // 0x76f2f0
    unsigned last=unsigned(db.mHeap.size())-1;
    if (i!=last) {
        Exchange(db,i,last);
        // The original also uses just the downward pass for a non-root erase.
        Demote(db,i,last);
    }
    int handle=db.mHeap.back().handle;
    db.mIndices[handle]=db.mFree;
    db.mFree=handle;
    db.mHeap.pop_back();
}

int Insert(EntityDB& db,Prop& prop) {                                        // 0x76e450
    int index=int(db.mHeap.size()),handle=db.mFree;
    if (handle==-1) {
        handle=int(db.mIndices.size());
        db.mIndices.push_back(index);
    } else {
        db.mFree=db.mIndices[handle];
        db.mIndices[handle]=index;
    }
    try {
        db.mHeap.push_back({prop.mPriority,prop.mPriorityTick,ScopedWeakPtr<Entity>(&prop),handle});
    } catch (...) {
        db.mIndices[handle]=db.mFree;
        db.mFree=handle;
        throw;
    }
    Promote(db,unsigned(index));
    return handle;
}
} // namespace

void Prop::AddBoundedProp(float priority) {
    if (!mSim || !mSim->mEntities) throw std::logic_error("bounded prop requires a simulation entity database");
    float rounded=std::ceil(priority);
    mPriority=rounded>=-0x1p31f && rounded<0x1p31f ? int(rounded):INT_MIN;
    mPriorityTick=mSim->mTick;
    mBoundedHandle=mSim->mEntities->QueueBoundedProp(*this);
}

int EntityDB::QueueBoundedProp(Prop& prop) {                                  // 0x76d670
    while (mHeap.size()>=MaxBoundedProps) {
        auto* entity=mHeap.front().entity.Get();
        RemoveAt(*this,0);
        if (entity) {
            entity->AsProp()->mBoundedHandle=-1;
            MarkDestroyed(*entity);
        }
    }
    return Insert(*this,prop);
}

void EntityDB::RemoveBoundedProp(int handle) {                               // 0x76d740
    RemoveAt(*this,unsigned(mIndices.at(unsigned(handle))));
}
} // namespace Moho
