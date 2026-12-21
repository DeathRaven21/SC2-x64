#include "keysort_fixture.h"
#include "gpg/Sort.h"

namespace keysort {
static bool Less(const Key& a,const Key& b) { return a.x<b.x; }
void Sort(Key* data,unsigned count,unsigned budget) {
    if (count==budget) gpg::Sort(data,data+count,Less);
    else gpg::sort_detail::SortRange(data,data+count,budget,Less);
}
void Pop(Key* data,unsigned count) {
    gpg::sort_detail::PopHeap(data,data+count,Less);
}
}
int main(int argc,char** argv) { return keysort::Run(argc,argv); }
