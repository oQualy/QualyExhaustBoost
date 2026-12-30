#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace LiveWave {
inline bool exhaust(unsigned layer) noexcept {return layer==1||layer==3||layer==5;}
inline int target(int original,int db) noexcept {
    // The native signed centidB gate at RVA 4ee8e47 considers <= -99 dB silent.
    if(original<=-9900||original>2400||db<=0)return original;
    return std::min(original+100*std::clamp(db,0,8),std::max(original,1800));
}
inline float bound(float native,float modified,int db) noexcept {
    if(!std::isfinite(native)||!std::isfinite(modified)||native<=0||modified<=native||db<=0)return native;
    return std::min(modified,native*std::pow(10.f,std::clamp(db,0,8)/20.f));
}
// The workshop profile remains the stable user configuration; only this
// verified post-normalization output stage gets the additional dry presence.
inline constexpr int output_db(int profile) noexcept {
    return profile==3?3:profile==5?5:profile==8?9:std::clamp(profile,0,8);
}
inline float gain(float native,int db) noexcept {
    if(!std::isfinite(native)||native<=0||db<=0)return native;
    // This is the graph output gain AFTER crossfade normalization; keep the
    // native relative dynamics and spatial graph, no per-wave duplication.
    const float want=native*std::pow(10.f,std::clamp(db,0,9)/20.f);
    return std::min(want,std::max(native,7.9432823f)); // native control cap +18 dB
}
// No shared group may be boosted: a group that also has non-exhaust
// voices is left entirely native, even when those voices are momentarily quiet.
struct Groups {
    unsigned exhaustMask=0,otherMask=0;
    void add(unsigned group,unsigned layer) noexcept {
        if(group>=6)return;
        (exhaust(layer)?exhaustMask:otherMask)|=1u<<group;
    }
    bool eligible(unsigned group) const noexcept {
        return group==1&&(exhaustMask&(1u<<group))&&!(otherMask&(1u<<group));
    }
};
}
