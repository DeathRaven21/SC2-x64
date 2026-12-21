#pragma once
#include "constructionbar_fixture.h"

namespace worldselect {
struct SelectionCase {
    U count,index,scroll,focus;
    bool right;
    U ordinal[24]{};
    explicit SelectionCase(U n) {
        count=(n%12<2)?n%2+1:(n%12==2?0:4+n%21);
        index=(n/11)%10;
        scroll=(n*3+5)%13;
        right=(n&1)!=0;
        focus=(n%13==10) ? 1 : 0;
        for (U i=0;i<count;++i) {
            switch (n%12) {
            case 0:case 1:case 2: ordinal[i]=(n/12)%9;break;
            case 3: ordinal[i]=1;break;
            case 4: ordinal[i]=i%2;break;
            case 5: ordinal[i]=i%2 ? 1 : 14;break;
            case 6: ordinal[i]=9;break;
            default: ordinal[i]=(n+(n%2 ? 7 : 5)*i)%16;break;
            }
        }
    }
};
} // namespace worldselect
