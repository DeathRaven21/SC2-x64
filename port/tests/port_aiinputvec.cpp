#include "aiinputvec_fixture.h"
#include "../src/moho/PositionList.h"
#include <cstring>

namespace inputvec {
struct Native {
    static void Insert(const V* values,U old,U cap,U pos,U n,U source) {
        std::vector<V> out;
        out.reserve(cap);
        out.assign(values,values+old);
        const V& fill=source<old ? out[source] : values[source];
        auto it=Moho::InsertPositions(out,pos,n,fill);
        Dump(out.data(),U(out.size()),U(out.capacity()),U(it-out.begin()));
    }
    static void Finish() {
        std::vector<V> points(1);
        try {
            Moho::InsertPositions(points,1,0x15555555,points[0]);
            Check(false);
        } catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && points.size()==1);
        }
    }
};
} // namespace inputvec

int main(int argc,char** argv) {
    return inputvec::Run<inputvec::Native>(argc>1 ? std::atoi(argv[1]) : 1024);
}
