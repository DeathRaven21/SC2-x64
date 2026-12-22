#pragma once
#include <memory>
#include <vector>

namespace Moho {
class CMauiControl;
struct ID3DRenderTarget;
namespace draw {
struct SceneTargets;
struct ViewportIndicators;

// Simulation receipt and display submission update these at different points.
struct SceneFrameTime {
    static inline int tick=0;                                                 // 0x18c98b4
    static inline float fraction=0,seconds=0;                                 // 0x18c98b0,0x18ca58c
    static inline float displayedFraction=0;                                  // 0x18ca55c
    static inline unsigned started=0,completed=0;                             // 0x18ca560,0x18ca584
    static void Update(int tick,float fraction,float elapsed);               // 0xa04ed0
};

class ViewportList {
public:
    struct Entry {
        ViewportIndicators* view;
        int head;
        int priority;
    };
    using List=std::vector<Entry>;
    struct Host {
        virtual ~Host()=default;
        virtual void ResetCounters()=0;                                      // CD3DDevice::ResetCounters
        virtual void UpdateView(ViewportIndicators&);                         // view +0x04
        virtual void PrepareView(ViewportIndicators&);                        // view +0x0c
        virtual void DrawHead(unsigned,const List&,int row,int col)=0;        // 0xa01d30
        virtual void Capture(int row,int col,bool preview,
                             std::shared_ptr<ID3DRenderTarget>)=0;            // 0x9feeb0
    };

    // Views remain owned by the UI. Removing or hiding a view detaches it
    // before its control and camera are destroyed.
    void Add(ViewportIndicators&,int head,int priority);                        // 0xa04c70
    void Remove(const ViewportIndicators&);                                    // 0xa04cd0
    void SetHidden(CMauiControl&,ViewportIndicators&,int priority,bool);        // 0xc20360
    const List& Entries() const { return entries; }
    void Render(Host&,const SceneTargets&);                                    // 0xa00580
private:
    List entries;                                                              // +0xc70
    static inline bool rendering=false;                                        // 0x18f9528
};
} // namespace draw
} // namespace Moho
