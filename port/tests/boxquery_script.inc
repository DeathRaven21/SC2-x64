#include <cmath>
static int Run(int n) {
    floats::Random r{0xb879b0};
    auto f = [&] { return r.Value()/800.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Vector3 center = v(), extent{std::abs(f()),std::abs(f()),std::abs(f())};
        AxisAlignedBox box{center-extent,center+extent};
        Vector3 p = v()*2, d = v();
        float cosine = std::abs(f()), range = std::abs(f())*3, radius = std::abs(f());
        switch (i%20) {
        case 0: p = center; break;
        case 1: p = box.low; d = {}; break;
        case 2: p = box.high; range = 0; break;
        case 3: d = {0,1,0}; radius = 0; break;
        case 4: cosine = 1; d = center-p; break;
        case 5: d.x = 1.e-5f; d.y = -1.e-5f; break;
        case 6: d.y = 1.00001e-5f; d.z = -1.00001e-5f; break;
        case 7: d.z = floats::FromBits(0x7fc0abcd); break;
        case 8: box.high = box.low; break;
        case 9: p = box.low-d; range = 1; radius = 0; break;
        case 10: d = {}; break;
        case 11: d = {1,0,0}; p = box.low-Vector3{1,radius,0}; range = 2; break;
        case 12: p = box.high+Vector3{radius,radius,radius}; d = {-.6f,0,-.8f}; break;
        case 13: d = {0,-1,0}; cosine = .99999994f; p = center+Vector3{0,2,0}; break;
        case 14: p = box.high+d; d = d*(-1.f); break;
        case 15: d = {f(),0,0}; break;
        case 16: p = p*25; d = d*1.e-4f; break;
        case 17: cosine = 0; radius = -radius; break;
        case 18: box.low.y = box.high.y; break;
        }
        Cone cone{p,d,cosine};
        float a = -1, b = -1;
        bool hit = RayBox(box,p,d,a), hitInv = RayBoxInverse(box,p,d,b);
        floats::Print(a);
        floats::Print(b);
        printf("%d%d%d%d%d\n",hit,hitInv,Intersects(box,cone),Intersects(box,cone,range),
               Intersects(box,Capsule{p,d,radius,range}));
    }
    return 0;
}
