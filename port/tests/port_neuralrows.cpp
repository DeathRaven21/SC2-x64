#include "neuralrows_fixture.h"
#include "../src/moho/NeuralNetwork.h"
#include <stdexcept>

namespace neuralrows {
struct Native {
    using Matrix=Moho::NeuralNetworkLayer::Matrix;
    Matrix data;

    static void Setup() {
        bool length=false;
        Matrix temp;
        try { temp.reserve(temp.max_size()+1); }
        catch (const std::length_error&) { length=true; }
        Check(length && temp.empty());
    }
    void Reserve(U n) { data.reserve(n);Check(data.capacity()>=n); }
    void Insert(U pos,U count,const Row& row) {
        data.insert(data.begin()+pos,count,row);
    }
    void Resize(U size) { data.resize(size); }
    void Erase(U first,U last) {
        auto it=data.erase(data.begin()+first,data.begin()+last);
        Check(unsigned(it-data.begin())==first);
    }
    void Layout() const {
        Print(unsigned(data.size()));
        for (const auto& row:data) {
            Print(unsigned(row.size()));
            for (float v:row) Print(v);
        }
    }
    void Change(U row,float v) { if (!data[row].empty()) data[row][0]=v; }
    void Assign(const Native& other) { data=other.data; }
    void Swap(Native& other) { data.swap(other.data); }
    void MoveToEmpty() {
        Native dest;
        dest.data.reserve(data.size());
        for (auto& row:data) {
            dest.data.push_back(std::move(row));
            Check(row.empty());
        }
        dest.Layout();
        Layout();
    }
    static void CopyRow(const Row& row) {
        Row first(row),second(first);
        Check(first.data()!=row.data() && second.data()!=first.data());
        first[0]+=1;
        second.swap(first);
        const Row* values[]={&first,&second,&row};
        for (const auto* value:values) {
            Print(value->front());Print(value->back());
        }
    }
};
} // namespace neuralrows
int main(int argc,char** argv) { return neuralrows::Run<neuralrows::Native>(argc,argv); }