#pragma once
#include "abilityvec_fixture.h"
#include "gpg/RVectorType.h"

namespace abilityvec {
// The retail subrecords have no assigned serializer. Test-only per-element
// callbacks verify framing, ownership and copying of the temporary record.
template<class T,void (*Sample)(T&,U,bool)> struct Driver {
    using Vector=std::vector<T>;
    Vector data;
    gpg::RType* t=gpg::RTYPE_Of<Vector>();
    gpg::RType* element=gpg::RTYPE_Of<T>();
    const gpg::RIndexed* index=t->IsIndexed();
    static inline gpg::RRef owner{};

    Driver() {
        Check(t->mSize==sizeof(Vector) && t->mSerLoad && t->mSerSave && index && !t->IsPointer());
        Check(!element->mSerLoad && !element->mSerSave && element->mSize==sizeof(T));
        Check(gpg::RTYPE_FindNamed(t->GetName())==t);
        std::printf("%s %d\n",t->GetName(),t->mVersion);
        owner={&data,t};
        element->mSerSave=[](gpg::WriteArchive* a,void* item,int version,gpg::RRef* context) {
            Check(context==&owner && !version);
            auto code=Code(ordinal++);
            Sample(*static_cast<T*>(item),code,false);
            a->WriteUInt(code);
        };
        element->mSerLoad=[](gpg::ReadArchive* a,void* item,int version,gpg::RRef* context) {
            Check(context && !context->mObj && !context->mType && !version);
            unsigned code=0;
            a->ReadUInt(&code);
            Check(code==Code(ordinal++));
            Sample(*static_cast<T*>(item),code,true);
        };
    }
    ~Driver() {
        element->mSerSave=nullptr;
        element->mSerLoad=nullptr;
    }
    void Verify(Vector& v,bool fill) {
        Check(unsigned(index->GetCount(&v))==Count());
        for (U i=0;i<Count();++i) {
            auto ref=index->SubscriptIndex(&v,int(i));
            Check(ref.mType==element && ref.mObj==&v[i]);
            Sample(v[i],Code(i),fill);
            if (!i && fill) {
                alignas(T) unsigned char raw[sizeof(T)];
                auto* copy=new(raw) T(v[i]);
                Sample(*copy,Code(i),false);
                copy->~T();
            }
        }
    }
    void Save(FILE* file,U n) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Vector previous;
        for (trial=0;trial<n;++trial) {
            index->SetCount(&data,Count());
            Verify(data,true);
            Vector copy(data);
            Verify(copy,false);
            previous=copy;
            Verify(previous,false);
            if (trial==1) data.reserve(32);
            if (trial%2) data.swap(copy);
            Verify(data,false);
            Lexical(t->GetName(),t->GetLexical(owner),&data);
            ordinal=0;
            out.Write(t,&data,&owner);
            if (!data.empty()) {
                T extra{};
                Sample(extra,Code(Count()),true);
                out.Write(element,&extra,&owner);
            }
            Check(ordinal==data.size()+!data.empty());
        }
    }
    void Load(FILE* file,U n) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (trial=0;trial<n;++trial) {
            ordinal=0;
            in.Read(t,&data,&owner);
            Verify(data,false);
            if (Count()) {
                T extra{};
                gpg::RRef blank{};
                in.Read(element,&extra,&blank);
                Sample(extra,Code(Count()),false);
            }
            Check(ordinal==data.size()+!data.empty());
        }
    }
};
} // namespace abilityvec
