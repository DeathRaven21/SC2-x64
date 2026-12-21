#include "../src/moho/CommandVectors.h"
#include "blueprint_types.h"
#include "commandvectors_fixture.h"

namespace commandvectors {
using namespace Moho;
using namespace gpg;
static RType* types[2];
static const RIndexed* index[2];
template<class T> using List=fastvector_n<T,2>;

struct Native {
    List<EntId> ids;
    List<SOCellPos> cells;
    static void Init() {
        STI_RegisterCommandVectors();
        SER_RunHelpers();
        types[0]=bptest::Describe<fastvector<EntId>>();
        types[1]=bptest::Describe<fastvector<SOCellPos>>();
        for (U k=0;k<2;++k) {
            index[k]=types[k]->IsIndexed();
            Check(index[k]);
        }
    }
    static void Finish() {}
    template<class T> void Trace(List<T>& v) {
        constexpr bool cell=std::is_same_v<T,SOCellPos>;
        auto* idx=index[cell];
        Check(idx->GetCount(&v)==int(v.size()));
        Begin(unsigned(v.size()),unsigned(v.capacity()),v.mStart==v.mOriginal);
        for (U i=0;i<v.size();++i) {
            auto ref=idx->SubscriptIndex(&v,i),other=REF_MakeDynamic(&v[i]);
            Check(ref.mObj==&v[i] && ref.mType==RTYPE_Of<T>() && ref.mObj==other.mObj && ref.mType==other.mType);
            U word;
            std::memcpy(&word,&v[i],4);
            Show(word);
        }
        bptest::Lexical(types[cell],&v);
    }
    template<class T> void Seed(List<T>& v,U i) {
        constexpr U k=std::is_same_v<T,SOCellPos>;
        index[k]->SetCount(&v,(i+3*k)%9);
        Trace(v);
        for (U j=0;j<v.size();++j) {
            U val=Value(i,j+k);
            std::memcpy(&v[j],&val,4);
        }
        index[k]->SetCount(&v,(i*5+k)%11);
        Trace(v);
        T data[11]{};
        Check(std::copy(v.begin(),v.end(),data)==data+v.size());
        Check(!std::memcmp(data,v.begin(),v.size()*4));
    }
    void Build(U i) {
        Seed(ids,i);
        Seed(cells,i);
        auto copy=cells;
        SOCellPos added[3];
        U bits[]{Value(i,12),Value(i,13),Value(i,14)};
        std::memcpy(added,bits,sizeof bits);
        for (U n:{3u,1u,2u})
            copy.InsertRange(copy.begin()+copy.size()/(n+1),added,added+n);
        Trace(copy);
        cells=copy;
        index[1]->SetCount(&copy,i%4);
        cells=copy;
        Trace(cells);
        copy.ResetStorage();
        index[0]->SetCount(&ids,i%13);
        index[1]->SetCount(&cells,(i*7)%13);
        Trace(ids);
        Trace(cells);
    }
    void Save(FILE* f) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        w.Write(types[0],&ids,nullptr);
        w.Write(types[1],&cells,nullptr);
    }
    void Load(FILE* f) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ids.ResetStorage();
        cells.ResetStorage();
        index[0]->SetCount(&ids,3);
        index[1]->SetCount(&cells,4);
        r.Read(types[0],&ids,nullptr);
        r.Read(types[1],&cells,nullptr);
        Trace(ids);
        Trace(cells);
    }
};
} // namespace commandvectors
int main(int argc,char** argv) {
    return commandvectors::Cases<commandvectors::Native>(argc>1?std::atoi(argv[1]):256,"commandvectors64.tmp");
}
