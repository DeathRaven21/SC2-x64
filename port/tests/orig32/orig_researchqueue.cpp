#include "research_queue.h"
#include "vector_length.h"
#include "../researchqueue_fixture.h"

namespace researchqueue {
using bvser32::Word;
static script32::State* vm;
struct Observer {
    U* vt;
    research32::Ring link;
    research32::Queue* q;
    U index;
    static void __thiscall Receive(Observer* self,U event) {
        auto& q=*self->q;
        Event(self->index,event,q.values.Size(),q.type,q.dirty);
        if (self->index==1) Call(0x80b120,{P(&self->link)});
    }
};
struct Original : research32::World {
    research32::Queue queue;
    U q=P(&queue);
    U vt[1]{P(reinterpret_cast<void*>(Observer::Receive))};
    Observer observers[3]{{vt,{},&queue,0},{vt,{},&queue,1},{vt,{},&queue,2}};
    Original() : World(*vm) {
        queue.Init(entries[0]);
        for (auto& observer:observers) {
            auto& link=observer.link;
            Call(0x80b110,{P(&link)});
            link.prev=queue.head.prev;
            link.next=&queue.head;
            link.prev->next=&link;
            queue.head.prev=&link;
        }
    }
    ~Original() {
        for (auto& observer:observers) Call(0x80b140,{P(&observer.link)});
        Check(queue.head.next==&queue.head);
    }
    void Copies(const research32::List& middle) {
        research32::List source,assigned,empty;
        Check(Call(0x8ba8e0,{},{P(&source),P(&queue.values)})==P(&source));
        U target=source.Get(0),first=Word(target+4),temporary[2]{};
        Check(Call(0x8bbd10,{P(temporary)},{source.first,source.first+8})==P(temporary)+8);
        Check(Word(target+4)==P(temporary));
        Call(0x81afd0,{0,P(temporary)});
        Check(Word(target+4)==first);
        const research32::List* lists[]{&source,&middle,&source,&empty,&middle};
        for (auto* v:lists) {
            Check(Call(0x8ba9a0,{P(&assigned)},{P(v)})==P(&assigned));
            Show(assigned.Size());Show((assigned.cap-assigned.first)/8);
            for (U i=0;i<assigned.Size();++i) {
                U entry=assigned.Get(i),it=0;
                Show(Word(entry+0x40));
                Call(0x8baaf0,{P(&it),0,P(&entry)},{assigned.first,assigned.last});
                Check(it>=assigned.first && it<assigned.last);
                Show((it-assigned.first)/8);
            }
            for (U p=Word(target+4);p;p=Word(p+4))
                if (assigned.first<=p && p<assigned.last) Show((p-assigned.first)/8);
        }
        Call(0x813470,{0,0,0,0,P(&assigned)});
        Call(0x8119d0,{0,0,0,0,P(&source)});
        Check(!assigned.first && !assigned.last && !assigned.cap);
        Check(!source.first && !source.last && !source.cap);
    }
    void Slice() {
        research32::List copy;
        for (U i=0;i<Count();++i)
            Call(0x8b9be0,{queue.values.first+i*8},{P(&copy)});
        Check(copy.Size()==Count());
        U result=0;
        Call(0x8133d0,{0,0,0,0,0,P(&copy)},{P(&result),copy.first+8,copy.last-8});
        Check(result==copy.first+8 && copy.Size()==2);
        Copies(copy);
        for (U i=0;i<copy.Size();++i) Show(Word(copy.Get(i)+0x40));
        Call(0x8133d0,{0,0,0,0,0,P(&copy)},{P(&result),copy.first,copy.last});
        Check(!copy.Size());
        Call(0xbbc8a0,{},{copy.first});
    }
    U Count() { return queue.values.Size(); }
    U Id(U i) { return Word(queue.Get(i)+0x40); }
    void Issue(U army,U id,U tech,bool clear) {
        research32::Issue(sim,army,id,tech,3,clear);
    }
    void Submit(U sender,U id,bool clear) {
        Word(sim+0x954)=sender;
        U order[]{id,0,77,1,1};
        Call(0x87cc40,{0,sim},{P(order),U(clear)});
    }
    void Status() {
        Check(Call(0x8bfeb0,{q})==P(&queue.values));
        Check(Call(0x8bfec0,{q})==queue.Get(0));
        Check(Call(0x8bfee0,{q})==queue.Get(1));
        Check(Call(0x8bff10,{q})==queue.Get(Count()-1));
        Check(!queue.Get(Count()));
        Show(queue.dirty);Show(queue.type);Show(queue.word20);Show(Count());
        Show((queue.values.cap-queue.values.first)/8);
        Show(Call(0x8bffd0,{0,0,q},{~0u}));
        for (U i=0;i<Count();++i) {
            U c=queue.Get(i);
            Check(c && c==queue.values.Get(i));
            Show(Id(i));Show(Word(c+0x44));Show(Word(c+0x48));Show(Word(c+0x58)==entries[0]);
            Show(Call(0x8bffd0,{0,0,q},{Id(i)}));
        }
        queue.dirty=false;
    }
    void Create(U id) { World::Create(id,0,id*5,4,1); }
    void Insert(U id,int index) { Call(0x8bff60,{Find(id)},{q,U(index)}); }
    void Append(U id) { Call(0x8c0010,{q},{Find(id)}); }
    void Pop() { Call(0x8c0030,{q}); }
    U RemoveAt(U slot) { return Call(0x8c0080,{q},{slot})&255; }
    U Remove(U id) { return Call(0x8c00e0,{q},{Find(id)})&255; }
    void RotateFront() { Call(0x8c0130,{0,q}); }
    U RotateAt(U slot) { return Call(0x8c0210,{0,slot},{q})&255; }
    U Rotate(U id) { return Call(0x8c0380,{0,0,0,0,0,q},{Find(id)})&255; }
    void Clear() { queue.Clear(); }
    void Cancel() { Call(0x8c04c0,{q}); }
    void End() {
        research32::Frame frame;
        Advance(frame,false);
        U first=Word(frame.Obj()+0x118),last=Word(frame.Obj()+0x11c);
        Show((last-first)/4);
        for (U p=first;p<last;p+=4) Show(Word(p));
        U digest[4]{};
        Digest(digest);
        for (U x:digest) Show(x);
        Show(vm->Top());
        Check(!Word(db+12));
    }
};
} // namespace researchqueue
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    research32::Prepare();
    int status;
    {
        script32::State state;
        researchqueue::vm=&state;
        status=researchqueue::Cases<researchqueue::Original>(argc>1 ? std::atoi(argv[1]):256);
    }
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    researchqueue::Check(bvser32::Word(0x1480b0c)==0x8ba989);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x8151a0);
    researchqueue::Check(vector32::captured);
    return status;
}
