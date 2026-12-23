#include "KoreArchiveInternal.h"
#include <algorithm>
#include <unordered_set>

namespace Moho::Kore::detail {
namespace {
void SaveThread(WriteArchive* a,void* p,int,RRef* owner,SerSaveConstructResult* out) { // 0x4dfd40
    auto& root=Context(owner);
    bool existing=p==&root;
    a->WriteBool(existing);
    out->mState=existing ? kTrackUnowned : kTrackOwned;
    out->mSaveFields=!existing;
}
void LoadThread(ReadArchive* a,int,RRef* owner,SerConstructResult* out) {          // 0x4dfe50
    auto& root=Context(owner);
    bool existing=false;
    a->ReadBool(&existing);
    // Both the supplied root and the coroutines it creates stay VM-owned.
    out->SetOwned(REF_Make(existing ? &root : root.NewThread()),existing ? 1 : 0);
}
void SaveExecution(WriteArchive* a,void* p,int,RRef* owner) {                     // 0x4e2460
    auto& state=*static_cast<State*>(p);
    auto& t=state.thread;
    a->WriteInt(t.status);
    a->WriteUInt(t.capacity);
    a->WriteInt(t.base);
    a->WriteInt(int(state.stack.size()));
    for (auto& value:state.stack) WriteValue(*a,value,owner);
    a->WriteInt(t.allocated ? int(t.frames.size()) : -1);
    for (auto frame:t.frames) {
        a->WriteInt(frame.callerBase);
        a->WriteInt(frame.instruction);
        a->WriteInt(frame.tailCalls);
        a->WriteInt(frame.results);
    }
    WriteValue(*a,t.globals,owner);
    for (auto [offset,cell]:t.open) {
        a->WriteInt(offset);
        WritePtr(*a,cell,owner);
    }
    a->WriteInt(-1);
}
void LoadExecution(ReadArchive* a,void* p,int,RRef* owner) {                      // 0x4e20e0
    auto& state=*static_cast<State*>(p);
    auto& t=state.thread;
    CompleteAfterRead(t,[&] {
        int top=0,count=0;
        a->ReadInt(&t.status);
        a->ReadUInt(&t.capacity);
        a->ReadInt(&t.base);
        a->ReadInt(&top);
        if (top<0 || unsigned(top)>t.capacity || t.capacity>1u<<20 || t.base<0 || t.base>top)
            throw std::runtime_error("invalid Lua thread stack");
        for (int i=0;i<top;++i) state.stack.push_back(ReadValue(*a,owner));
        a->ReadInt(&count);
        if (count< -1 || count>top) throw std::runtime_error("invalid Lua thread frame count");
        t.allocated=count>=0;
        for (int i=0;i<count;++i) {
            auto& frame=t.frames.emplace_back();
            a->ReadInt(&frame.callerBase);
            a->ReadInt(&frame.instruction);
            a->ReadInt(&frame.tailCalls);
            a->ReadInt(&frame.results);
            if (frame.callerBase<0 || frame.callerBase>top || frame.instruction< -1 ||
                frame.results< -1 || frame.results>255 || frame.tailCalls<0)
                throw std::runtime_error("invalid Lua thread frame");
        }
        t.globals=ReadValue(*a,owner);
        std::unordered_set<int> slots;
        for (;;) {
            int offset=-1;
            a->ReadInt(&offset);
            if (offset==-1) break;
            if (offset<0 || offset>=top || !slots.insert(offset).second)
                throw std::runtime_error("invalid Lua open upvalue");
            auto* uv=ReadPtr<UpValue>(*a,owner);
            if (!uv) throw std::runtime_error("missing Lua open upvalue");
            t.open.emplace_back(offset,uv);
        }
        // The original loader prepends each link as it reads the list.
        std::reverse(t.open.begin(),t.open.end());
    });
}
} // namespace
void RegisterThreads() {
    Construct<State>(LoadThread,SaveThread);
    Fields<State>(LoadExecution,SaveExecution);
}
} // namespace Moho::Kore::detail
