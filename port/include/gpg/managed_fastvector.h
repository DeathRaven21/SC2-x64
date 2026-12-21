#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <memory_resource>
#include <stdexcept>
#include <vector>

namespace gpg {

// 0x616880, 0x616970 and 0x61c220 store nontrivial records. Keep the
// capacity and insertion rules of fastvector, with element lifetimes managed
// by vector. Inline storage is used once per live buffer, including after
// ResetStorage. No capacity pointer is written into an object.
template<class T> class managed_fastvector {
    struct Storage final : std::pmr::memory_resource {
        void* buffer=nullptr;
        std::size_t count=0;
        bool used=false;
        void* do_allocate(std::size_t n,std::size_t alignment) override {
            if (!used && n<=count*sizeof(T) && alignment<=alignof(T)) {
                used=true;
                return buffer;
            }
            return std::pmr::new_delete_resource()->allocate(n,alignment);
        }
        void do_deallocate(void* p,std::size_t n,std::size_t alignment) override {
            if (p==buffer) used=false;
            else std::pmr::new_delete_resource()->deallocate(p,n,alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return this==&other;
        }
    } storage;
    std::pmr::vector<T> values{&storage};

    bool Contains(const T* p) const {
        const std::less<const T*> less;
        return !less(p,begin()) && less(p,end());
    }
protected:
    managed_fastvector()=default;
    managed_fastvector(const managed_fastvector&)=delete;
    ~managed_fastvector()=default;
    void Bind(void* buffer,std::size_t n) {
        storage.buffer=buffer;
        storage.count=n;
        values.reserve(n);
    }
    // Destroy live elements before the derived inline byte array expires.
    void Release() noexcept { std::pmr::vector<T>(&storage).swap(values); }

public:
    std::size_t size() const { return values.size(); }
    std::size_t capacity() const { return values.capacity(); }
    bool empty() const { return values.empty(); }
    bool IsInline() const { return values.data()==storage.buffer; }
    T* data() { return values.data(); }
    const T* data() const { return values.data(); }
    T* begin() { return data(); }
    T* end() { return data()+size(); }
    const T* begin() const { return data(); }
    const T* end() const { return data()+size(); }
    T& operator[](std::size_t i) { return values[i]; }
    const T& operator[](std::size_t i) const { return values[i]; }

    void clear() { values.clear(); }
    void ResetStorage() {
        if (IsInline()) clear();
        else {
            Release();
            values.reserve(storage.count);
        }
    }
    void reserve(std::size_t n) { values.reserve(n); }
    void resize(std::size_t n,const T& fill=T{}) {
        if (n>capacity() && Contains(std::addressof(fill))) {
            T safe(fill);
            reserve(n);
            values.resize(n,safe);
        } else {
            reserve(n);
            values.resize(n,fill);
        }
    }
    void EraseRange(T* first,T* last) {
        if (first!=last) values.erase(values.begin()+(first-begin()),values.begin()+(last-begin()));
    }
    void GrowInsert(std::size_t newCapacity,T* pos,const T* first,const T* last) {
        std::pmr::vector<T> next(&storage);
        next.reserve(newCapacity);
        next.insert(next.end(),begin(),pos);
        if (first!=last) next.insert(next.end(),first,last);
        next.insert(next.end(),pos,end());
        values.swap(next);
    }
    void InsertRange(T* pos,const T* first,const T* last) {
        if (first==last) return;
        const auto count=std::size_t(last-first);
        if (count>values.max_size()-size()) throw std::length_error("fastvector too long");
        const auto n=size()+count;
        if (n>capacity()) {
            const auto twice=capacity()>values.max_size()/2 ? n:2*capacity();
            GrowInsert(n>=twice ? n:twice,pos,first,last);
        } else {
            auto at=values.begin()+(pos-begin());
            if (Contains(first)) {
                std::vector<T> copy(first,last);
                values.insert(at,copy.begin(),copy.end());
            } else values.insert(at,first,last);
        }
    }
    managed_fastvector& operator=(const managed_fastvector& other) {
        if (this!=&other) {
            reserve(other.size());
            values.assign(other.begin(),other.end());
        }
        return *this;
    }
};

template<class T,std::size_t N>
class managed_fastvector_n : public managed_fastvector<T> {
    static_assert(N>0);
    alignas(T) std::byte buffer[N*sizeof(T)];
public:
    managed_fastvector_n() { this->Bind(buffer,N); }
    managed_fastvector_n(const managed_fastvector_n& other) : managed_fastvector_n() { *this=other; }
    managed_fastvector_n& operator=(const managed_fastvector_n& other) {
        managed_fastvector<T>::operator=(other);
        return *this;
    }
    ~managed_fastvector_n() { this->Release(); }
};

} // namespace gpg
