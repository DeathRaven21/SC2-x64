#pragma once
#include "neural_fixture.h"

namespace neuralrows {
using namespace neural;

template<class Matrix> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    floats::Random rng{0x668b40};
    Matrix::Setup();
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        auto first=Data(rng,i%7);
        auto second=Data(rng,1+rng.Next()%5);
        auto third=Data(rng,2+rng.Next()%6);
        Matrix rows;
        rows.Reserve(0);
        rows.Insert(0,2,first);
        rows.Insert(1,3,second);
        rows.Reserve(19);
        rows.Insert(4,3,third);       // inserted run exceeds trailing length
        rows.Insert(i%4,2,second);    // shifted tail exceeds inserted length
        rows.Insert(10,0,first);
        rows.Layout();
        Matrix copy(rows);
        copy.Change(i%5,float(i));
        rows.Erase(2,6);
        copy.Layout();
        rows.Layout();
        rows.Assign(copy);            // reuses reserved space
        rows.Assign(rows);
        rows.Erase(4,4);
        rows.Resize(4);
        rows.Reserve(50);
        Matrix small;
        small.Assign(rows);
        small.Assign(copy);           // grows to fit
        small.Assign(rows);           // releases spare rows
        small.Layout();
        rows.Layout();
        copy.MoveToEmpty();
        copy.Assign(small);
        rows.Swap(copy);
        rows.Swap(rows);
        rows.Layout();
        Matrix empty;
        rows.Assign(empty);
        rows.Layout();
        Matrix cloned(empty);
        cloned.Layout();
        Matrix::CopyRow(third);
        std::putchar('\n');
    }
    return 0;
}
} // namespace neuralrows