#include "userqueue_fixture.h"
#include "../src/moho/UserCommandQueue.h"

namespace userqueue {
using namespace Moho;
struct Native {
    UserEntity unit;
    UserCommandDB db{0};
    UserCommandQueue queue{unit,db};
    Native() {
        unit.mId.value=24;
        for (int i=0;i<8;++i) {
            SSTICommandConstantData c;
            c.mId=i;
            db.Create(c,false,0);
        }
    }
    void Apply(U* ids,U n) {
        gpg::fastvector_n<int,4> data;
        data.resize(n,0);
        for (U i=0;i<n;++i) data[i]=int(ids[i]);
        queue.Apply(data);
    }
    void Advance(U beat) { queue.Advance(beat); }
    void Add(U id,U beat,U reference) { queue.Add(*db.Find(id),beat,reference); }
    void Remove(U id,U beat) { queue.Remove(*db.Find(id),beat); }
    void Clear(U beat) { queue.Clear(beat); }
    void Write(UserCommand* c) { Show(c?U(c->mConstant.mId):~0u); }
    void Read() {
        const auto n=queue.Count();
        const auto* first=queue.Commands().begin();
        const auto* end=queue.Commands().end();
        Check(n==U(end-first));
        Show(n);
        for (auto* link=first;link!=end;++link) Write(link->Get());
        Write(queue.Back());
        Write(queue.First());Write(queue.Last());
        for (U k=0;k<8;++k) {
            auto* command=db.Find(k);
            Show(queue.Contains(command));
            Show(command->Contains(unit));
        }
    }
};
} // namespace userqueue

int main(int argc,char** argv) {
    {
        // A local session can retire a predicted command before the next
        // queue refresh. Never dereference it after its database entry goes.
        userqueue::Native pending;
        pending.Add(7,3,~0u);
        pending.db.Remove({7});
        userqueue::Check(!pending.queue.First() && !pending.queue.Last());
        pending.Add(6,4,~0u);
        userqueue::Check(pending.queue.First()==pending.db.Find(6));
        pending.db.Remove({6});
        userqueue::Check(!pending.queue.First() && !pending.queue.Last());
    }
    return userqueue::Run<userqueue::Native>(argc,argv);
}
