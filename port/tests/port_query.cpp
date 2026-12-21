#include "query_fixture.h"

static bool Apply(const QueryContext& c,U* p,U n,bool flush,bool reset) {
    Check(!CreateQuery10(c));
    auto q=CreateQuery9(&device,c);
    Check(q.use_count()==1);
    auto* q9=static_cast<QueryD3D9*>(q.get());
    Check(q9->Handle()==(supported ? &handle : nullptr));
    q->Begin();
    q->End();
    bool ok=q->GetData(p,n,flush);
    if (reset) {
        q9->Reset();
        Check(!q9->Handle());
        q->Begin();
        q->End();
        Check(!q->GetData(p,n,flush));
    }
    return ok;
}
#include "query_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 100); }
