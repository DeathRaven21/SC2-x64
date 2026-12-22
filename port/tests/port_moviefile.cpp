#include "MovieFile.h"
#include "moviefile_fixture.h"
#include <stdexcept>

namespace moviefile {
using Moho::MovieFile;
using Queue=Moho::MovieFileQueue;

struct Host : Moho::MovieFileHost {
    void SetPriority(int value) override { Check(value==1); }
    static U Id(void* p) { return p ? U(reinterpret_cast<std::uintptr_t>(p)) : ~0u; }
    void* OpenRead(const char* path) override { auto h=Open(path); return h==~0u?nullptr:reinterpret_cast<void*>(std::uintptr_t(h)); }
    bool Close(void* p) override { return moviefile::Close(Id(p)); }
    bool Read(void* p,void* dst,U bytes,U& got) override { return moviefile::Read(Id(p),dst,bytes,got); }
    U Seek(void* p,int delta,U origin) override { return moviefile::Seek(Id(p),delta,origin); }
    Wide Size(void* p) override { return moviefile::Size(Id(p)); }
};
struct Native {
    Host host;
    Queue queue{host,Queue::Mode::Manual};
    MovieFile first{queue},second{queue};
    MovieFile& Reader(U i) { return i?second:first; }
    U Pending() { return queue.Pending(); }
    U Capacity() { return queue.Capacity(); }
    void State(U i) {
        auto& r=Reader(i);
        Trace('o',U(r.OpenStatus())); Trace('c',U(r.CloseStatus())); Trace('r',U(r.ReadStatus()));
        Trace('n',r.BytesRead()); Trace('t',r.TotalRead());
    }
    void Open(U i,const char* name) { Reader(i).Open(name); }
    void Close(U i) { Reader(i).Close(); }
    void Read(U i,void* dst,Wide n) { Reader(i).Read(dst,n); }
    void Drain() { queue.Drain(); }
    Wide Seek(U i,std::int64_t pos,U mode) { return Reader(i).Seek(pos,mode); }
    Wide Size(U i) { return Reader(i).Size(); }
};

static void CheckThread() {
    struct ThreadHost : Host {
        int priority=0,closed=0;
        void SetPriority(int value) override { priority=value; }
        void* OpenRead(const char*) override { return this; }
        bool Close(void* file) override { ++closed; return file==this; }
        bool Read(void* file,void* dst,U bytes,U& got) override {
            Check(file==this);
            std::memset(dst,42,got=bytes);
            return true;
        }
    } host;
    Queue queue(host);
    for (int n=0;n<3;++n) {
        Check(queue.Capacity()==0);
        MovieFile first(queue),second(queue);
        first.Open("first");
        second.Open("second");
        first.Read(data[0],20);
        second.Read(data[1],10);
        first.Close();
        second.Close();
        queue.Drain();
        Check(host.priority==1 && data[0][19]==42 && data[1][9]==42);
        Check(first.TotalRead()==20 && second.BytesRead()==10);
        Check(second.CloseStatus()==MovieFile::Status::Complete);
    }
    Check(host.closed==6);
    {
        MovieFile early(queue);
        early.Open("interrupted");
    }
    Check(host.closed==7 && !queue.Pending() && !queue.Capacity());
    constexpr U limit=0xffffffffu/24;
    Check(Queue::NextCapacity(limit-2)==limit-1);
    try { Queue::NextCapacity(limit); Check(false); }
    catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"deque<T> too long")); }
}
} // namespace moviefile
int main(int argc,char** argv) {
    moviefile::CheckThread();
    return moviefile::Run<moviefile::Native>(argc,argv);
}
