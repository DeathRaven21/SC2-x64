#include "sti_command_copy.h"

namespace sticmd {
static void Run(U n) {
    gpg::fastvector_n<EntId,2> retained;
    for (U i=0;i<n;++i) {
        SSTICommandVariableData v;
        Fill(v,i);
        EntId words[]{{0xffeeddcc},{0xacbd2201},{i},{~i}};
        v.mEntities.InsertRange(i%2 ? v.mEntities.end():v.mEntities.begin(),words,words+i%5);
        SSTICommandVariableData copy(v);
        Check(copy.mEntities.begin()!=v.mEntities.begin() && copy.mCells.begin()!=v.mCells.begin());
        Trace(copy);
        SSTICommandVariableData assigned;
        Fill(assigned,i+1);
        assigned=v;
        Trace(assigned);
        retained=copy.mEntities;
        Show(U(retained.size()));
        Show(U(retained.capacity()));
        v.mEntities.ResetStorage();
        for (U j=0;j<retained.size();++j) Check(retained[j].value==copy.mEntities[j].value);
        std::putchar('\n');
    }
}
} // namespace sticmd

int main(int argc,char** argv) {
    sticmd::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
