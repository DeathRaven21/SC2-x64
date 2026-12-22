#include "gpg/fastvector.h"
#include "uiptrvec_fixture.h"

namespace uiptrvec {
struct Native {
    gpg::fastvector_n<U*,2> storage;
    explicit Native(U) {}
    void Reserve(U n) { storage.reserve(n); }
    void Insert(U at,U** source,U count) {
        storage.InsertRange(storage.begin()+at,source,source+count);
    }
    void Reset() { storage.ResetStorage(); }
    void Print() {
        std::printf(" [%u/%u/%d]",U(storage.size()),U(storage.capacity()),storage.mStart==storage.mOriginal);
        for (auto* value:storage) Values::Show(value);
    }
    void Copy(U** source,U count,U add) {
        U* out[48]{};
        Check(std::copy(source,source+count,out)==out+count);
        if (add) Check(std::copy_backward(out,out+count,out+count+add)==out+add);
        for (U k=0;k<count+add;++k) Values::Show(out[k]);
    }
};
} // namespace uiptrvec
int main(int argc,char** argv) { return uiptrvec::Run<uiptrvec::Native>(argc,argv); }
