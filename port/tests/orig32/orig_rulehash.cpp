#include "rules_runtime.h"
#include "../rulehash_fixture.h"

namespace rulehash {
using namespace runtime32;

struct Ops {
    U construct,destroy,insert,bucket,freeList,freeVector,vectorInsert,copyList,erase;
};
constexpr Ops methods[]={
    {0x5bbde0,0x5b39f0,0x5d2c20,0x5c0950,0x5bbf10,0x5bbf50,0x5cd800,0x5d5820,0x5d35a0},
    {0x5bbf80,0x5b3a30,0x5d2db0,0x5c0ad0,0x5bc0a0,0x5bc0e0,0x5cda70,0x5d58e0,0x5d36e0},
    {0x5bc110,0x5b3a70,0x5d2f40,0x5c0c40,0x5bc230,0x5bc270,0x5cdce0,0x5d59a0,0x5d3820}
};
struct Link { Link *next,*prev; U key; void* object; };
struct Table {
    U compare,proxy;
    Link* head;
    U size,vecProxy;
    Link **starts,**last,**limit;
    U mask,count;
    float load;
};
static_assert(sizeof(Table)==44);
struct Result { Link* node; unsigned char valid; };
static Result Put(Table* table,const Ops& ops,U key,void* object) {
    struct { U key; void* value; } entry{key,object};
    Result result{};
    Require(Call(ops.insert,{P(table)},{P(&result),P(&entry),P(table->head)})==P(&result));
    Require(result.node && result.node->key==key);
    return result;
}
struct Map {
    const Ops& ops;
    Table table{};
    explicit Map(unsigned kind) : ops(methods[kind]) {
        U compare=0;
        Call(ops.construct,{},{P(&table),P(&compare)});
        Require(table.head && table.count==8 && table.load==4 && !table.size);
    }
    ~Map() {
        Call(ops.destroy,{P(&table)});
        Require(!table.head && !table.size && !table.starts);
    }
    void Insert(U key,void* token) {
        auto r=Put(&table,ops,key,token);
        std::printf("%u:%u ",Index(r.node->object),U(r.valid));
    }
    void Print() {
        std::printf("/%u:%u ",table.count,table.size);
        auto it=table.head->next;
        for (U i=0;i<table.size;++i) {
            Require(it!=table.head && it->next->prev==it);
            U bucket=Call(ops.bucket,{P(&it->key),0,0,0,P(&table)});
            std::printf("%u:%u ",Index(it->object),bucket);
            it=it->next;
        }
        Require(it==table.head);
        // Exercise list copying and partial/full release separately, as
        // well as the in-capacity branches of the bucket-array insertion.
        Table copy{};
        U compare=0;
        Call(ops.construct,{},{P(&copy),P(&compare)});
        auto list=P(&copy.proxy);
        Call(ops.copyList,{},{list,P(copy.head),P(table.head->next),P(table.head),0});
        Require(copy.size==table.size);
        auto item=copy.head->next;
        for (it=table.head->next;it!=table.head;it=it->next,item=item->next)
            Require(item->key==it->key && item->object==it->object);
        Require(item==copy.head);
        if (copy.size) {
            Link* next=nullptr;
            Call(ops.erase,{0,0,0,0,list,P(&next)},{P(copy.head->next)});
            Require(copy.size==table.size-1 && next==copy.head->next);
        }
        copy.last=copy.starts+3;
        auto vector=P(&copy.vecProxy);
        for (U i:{0u,5u}) {
            Link* example=table.head;
            Call(ops.vectorInsert,{0,2,vector},{P(copy.starts+i),P(&example)});
            Require(copy.starts[i]==example && copy.starts[i+1]==example);
        }
        Require(copy.last==copy.starts+7);
        Call(ops.freeVector,{0,0,0,0,vector});
        Call(ops.freeList,{list});
        Require(!copy.head && !copy.size && !copy.starts);
    }
};

struct Catalog {
    struct Entry {
        U* vtable;
        U index;
        static U __thiscall Delete(Entry* item,U flags) {
            Require(flags==1);
            std::printf("%u ",item->index);
            return P(item);
        }
    };
    U catalog=Make("");
    Entry owned[300]{};
    void Add(U kind,U key,U id) {
        static U vtable[]{0,0,P(reinterpret_cast<void*>(Entry::Delete))};
        owned[id]={vtable,id};
        auto* map=reinterpret_cast<Table*>(catalog+0x8c+44*kind);
        Require(Put(map,methods[kind],key,&owned[id]).valid);
    }
    ~Catalog() { Drop(catalog); }
};
void Extras() {
    for (U address:{0x5cb800u,0x5cb950u,0x5cbbc0u}) {
        U memory=Call(address,{1,1});
        Require(memory);
        Call(0xbbc8a0,{},{memory});
    }
    Require(Call(0x5ce030,{3},{0})==3);
    U result[2]{},identity=103,flag=1;
    Call(0x5d3900,{P(result),P(&identity)},{P(&flag)});
    Require(result[0]==identity && result[1]==1);
    U values[4]{5,3,2,1},copy[4]{};
    Call(0x5c4500,{P(copy),values[0]});
    Require(copy[0]==values[0]);
    for (unsigned i=1;i<3;++i) {
        Call(i==1 ? 0x5d1060 : 0x5d11a0,{P(copy+i),P(values+i)});
        Require(copy[i]==values[i]);
    }
    Require(Call(0x5d1350,{0,P(values),P(values+4)},{P(copy)})==P(copy+4));
    Require(std::equal(values,values+4,copy));
    copy[0]=0;
    Require(Call(0x5d5e10,{4,P(values)},{P(copy),P(copy+4)})==P(copy+4));
    Require(std::equal(values,values+4,copy));
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    runtime32::Install();
    rulehash::Extras();
    unsigned n=argc>1 ? std::atoi(argv[1]) : 96;
    for (unsigned i=0;i<n;++i) {
        rulehash::Map map(i%3);
        rulehash::Trial(map,i);
        rulehash::Teardown<rulehash::Catalog>(i);
        std::putchar('\n');
    }
}
