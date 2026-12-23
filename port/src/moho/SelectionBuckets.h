#pragma once
#include "UserSelectionInsert.h"
#include "SimVectorCount.h"

namespace Moho {
// The box drag owns one weak set for every priority up to the largest
// eligible value. A target can disappear while later bounds are queried.
class SelectionBuckets {
public:
    struct Row {
        mutable UserSelection units;
        void Prune() const {                                                     // 0x74d300
            for (auto it=units.begin();it!=units.end();) {
                if (it->second.Get()) ++it;
                else it=units.erase(it);
            }
        }
        Row()=default;
        Row(const Row& source) {
            source.Prune();
            units=source.units;
        }
        Row& operator=(const Row& source) {
            if (this!=&source) {
                // 0xc14680/0xc14710/0xc14880 clear the old tree first.
                // Reusing nodes could leave a repeated target in its old
                // position in the entity's weak list.
                units.clear();
                units=source.units;
            }
            return *this;
        }
    };
    std::size_t Size() const { return mRows.size(); }
    std::size_t Capacity() const { return mRows.capacity(); }
    const Row& operator[](std::size_t index) const { return mRows[index]; }
    void Reserve(std::size_t count) { mRows.reserve(SimVectorCount<12>(count)); }

    void Insert(std::size_t index,std::size_t count,const Row& source) {          // 0xc13b80
        constexpr std::size_t limit=0x15555555u;
        // 0xa47090 constructs from live iterators. InsertWeakRecords creates
        // its new slots up front, so prune the sources of those slots here.
        // Existing slots are assigned by tree copy and keep expired keys.
        if (count && count<=limit-Size() && index<=Size()) {
            source.Prune();
            const auto copied=count>Capacity()-Size() ? Size() : std::min(count,Size()-index);
            for (auto i=Size()-copied;i<Size();++i) mRows[i].Prune();
        }
        InsertWeakRecords<limit>(mRows,index,count,source);
    }
    void Erase(std::size_t first,std::size_t last) {                              // 0xc13af0
        if (first>last || last>Size()) throw std::out_of_range("selection bucket range");
        if (first==last) return;
        // The PC assigns the suffix into the gap, attaching fresh weak
        // records before releasing the tail.
        std::copy(mRows.begin()+last,mRows.end(),mRows.begin()+first);
        mRows.resize(Size()-(last-first));
    }
    void Resize(std::size_t size) {                                              // 0xc137a0
        if (size>Size()) Insert(Size(),size-Size(),{});
        else if (size<Size()) Erase(size,Size());
    }
    void Add(int priority,UserEntity& entity) {
        const auto n=std::size_t(std::max(priority,1));
        if (n>Size()) Resize(n);
        InsertUserSelection(mRows[n-1].units,&entity,&entity);
    }
    UserSelection First() {                                                      // 0xc0f8df
        UserSelection next;
        for (auto& bucket:mRows) {
            auto& row=bucket.units;
            for (auto it=row.begin();it!=row.end();) {
                if (auto* entity=it->second.Get()) {
                    InsertUserSelection(next,entity,entity);
                    ++it;
                } else it=row.erase(it);
            }
            if (!next.empty()) break;
        }
        return next;
    }
private:
    std::vector<Row> mRows;                                                      // 0xc13790
};
} // namespace Moho
