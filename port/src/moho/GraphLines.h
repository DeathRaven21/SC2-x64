#pragma once
#include "GraphLineEdges.h"
#include <map>
#include <memory>
#include <stdexcept>

namespace Moho {
struct ID3DTextureSheet;

// One draw group per shared texture owner. The original tree compares the
// control block, so two texture views with the same owner share a group.
class GraphLines {
public:
    using Texture=std::shared_ptr<ID3DTextureSheet>;
    using Lines=std::vector<CommandEdge*>;
    using Groups=std::map<Texture,Lines,std::owner_less<Texture>>;
    using Iterator=Groups::const_iterator;

    Iterator begin() const { return groups.begin(); }
    Iterator end() const { return groups.end(); }
    std::size_t size() const { return groups.size(); }
    void clear() { groups.clear(); }                                          // 0xa2af20
    static void CheckSize(std::size_t n) {
        if (n>0x0aaaaaa8u) throw std::length_error("map/set<T> too long");     // 0xa2c300
    }
    Lines& For(const Texture& texture) {                                       // 0xa2a010
        auto pos=groups.lower_bound(texture);
        if (pos!=groups.end() && !texture.owner_before(pos->first)) return pos->second;
        CheckSize(size());
        return groups.try_emplace(pos,texture)->second;                        // 0xa2adc0
    }
    bool Insert(const Texture& texture,const Lines& lines) {                   // 0xa2c150
        if (groups.find(texture)!=groups.end()) return false;
        CheckSize(size());
        groups.emplace(texture,lines);
        return true;
    }
    Iterator Erase(Iterator first,Iterator last) {                             // 0xa2c210
        if (first==end() && first!=last) throw std::out_of_range("invalid map/set<T> iterator");
        return groups.erase(first,last);
    }
    void Append(const Texture& texture,CommandEdge& edge) {
        if (texture) AppendLineEdge(For(texture),&edge);
    }
private:
    Groups groups;
};
} // namespace Moho
