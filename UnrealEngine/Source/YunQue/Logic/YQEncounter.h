#pragma once
#include "YQSpatial.h"
#include <cstddef>
#include <cstring>
#include <vector>

namespace YQ
{
// The near bank is a finite, curved cloud layer. Anchor its translation to
// the gallery station. Crossing the path, a full orbit and the V push-in
// then give real parallax against the more distant sky without camera lag.
inline V BankOrigin(V player)
{
    return Hall::Place(Hall::Chainage(player)-Hall::SpawnS,Hall::Radius-1712.9999,323.);
}

// Local, fixed camera-independent event. The trigger follows distance along the actual
// colonnade, so turning the camera or switching perspective never restarts the shot.
struct Encounter
{
    static constexpr double StartDelay = 4.2;
    static constexpr double Period = 83.;
    static constexpr double ClipLength = 20.;
    double local=-StartDelay;
    bool visible=false, call=false, surge=false;
    int number=0;
    double Seconds() const {return Bound(local,0.,ClipLength);}
    void Update(double seconds, V player)
    {
        surge=call=false;
        if (!std::isfinite(seconds) || seconds<0. || !player.finite()) return;
        const double s=Hall::Chainage(player);
        if (!visible && (s < -14000. || s>26500.))
        {
            local=-StartDelay;
            return;
        }
        const double before=local;
        local+=Bound(seconds,0.,.2);
        if (local>=Period) local-=Period;
        if ((before<0. && local>=0.) || local<before) ++number;
        visible=local>=0. && local<ClipLength;
        surge=visible && before<1.3 && local>=1.3;
        call=visible && before<8.38 && local>=8.38;
    }
};

class CloudSerpent
{
public:
    static constexpr int BoneCount=59;
    static constexpr int MaxFrames=2048;
    using Palette=std::array<Skin,BoneCount>;
    struct JointRecord { char name[24]{}; V pivot{}; };
    std::array<JointRecord,BoneCount> joints{};

    // YQM1. All numeric fields are little endian. No engine-specific struct layout or
    // ABI is serialized. Validate before making a clip visible in the game.
    bool Load(const std::uint8_t* src,std::size_t size)
    {
        frames=0; fps=0;
        keys.clear();
        if (!src || size<16 || std::memcmp(src,"YQM1",4)!=0) return false;
        const auto n=Read32(src+4), samples=Read32(src+8), rate=Read32(src+12);
        if (n!=BoneCount || samples<2 || samples>MaxFrames || rate<12 || rate>120) return false;
        if (size!=16u+n*36u+n*samples*28u) return false;
        if (samples-1u!=20u*rate) return false;
        const auto* p=src+16;
        for (int i=0;i<BoneCount;++i,p+=36)
        {
            JointRecord& j=joints[i];
            if (p[0]==0 || p[23]!=0) return false;
            std::memcpy(j.name,p,24);
            // Flight audio and gaze track palette element 1. A swapped
            // header could bind perfectly yet put both cues on the tail.
            if ((i==0 && std::strcmp(j.name,"Root")) || (i==1 && std::strcmp(j.name,"Head"))) return false;
            for (std::size_t k=std::strlen(j.name)+1;k<24;++k) if (p[k]!=0) return false;
            for (const char* c=j.name;*c;++c)
                if (*c!='_' && (*c<'a'||*c>'z') && (*c<'A'||*c>'Z') && (*c<'0'||*c>'9')) return false;
            for (int k=0;k<i;++k) if (!std::strcmp(j.name,joints[k].name)) return false;
            j.pivot=ReadV(p+24);
            if (!j.pivot.finite() || j.pivot.sq()>1.e9) return false;
        }
        keys.resize(n*samples);
        for (Key& k:keys)
        {
            k.p=ReadV(p);
            k.q=Q{ReadFloat(p+12),ReadFloat(p+16),ReadFloat(p+20),ReadFloat(p+24)};
            const double norm=k.q.dot(k.q);
            if (!(norm>=.999 && norm<=1.001) || !k.p.finite() || k.p.sq()>2.5e9)
            {
                keys.clear();
                return false;
            }
            p+=28;
        }
        fps=static_cast<int>(rate);
        frames=static_cast<int>(samples);
        return true;
    }
    bool IsReady() const {return frames>=2;}
    int FrameCount() const {return frames;}
    int Rate() const {return fps;}
    bool Sample(double seconds, Palette& out) const
    {
        if (!IsReady() || !std::isfinite(seconds)) return false;
        const double cursor=Bound(seconds*fps,0.,frames-1.);
        const int floorIndex=static_cast<int>(cursor);
        const int a=floorIndex<frames-1?floorIndex:frames-2;
        const double t=cursor-a;
        for (int j=0;j<BoneCount;++j)
        {
            const Key& ka=keys[a*BoneCount+j];
            const Key& kb=keys[(a+1)*BoneCount+j];
            out[j]=Skin::At(joints[j].pivot,Mix(ka.p,kb.p,t),Mix(ka.q,kb.q,t));
        }
        return true;
    }
private:
    struct Key {V p;Q q;};
    std::vector<Key> keys;
    int frames=0,fps=0;
    static std::uint32_t Read32(const std::uint8_t* p)
    {
        return std::uint32_t(p[0]) | std::uint32_t(p[1])<<8u |
               std::uint32_t(p[2])<<16u | std::uint32_t(p[3])<<24u;
    }
    static double ReadFloat(const std::uint8_t* p)
    {
        const std::uint32_t value=Read32(p);
        float f=0.f;
        static_assert(sizeof(float)==4);
        std::memcpy(&f,&value,4);
        return f;
    }
    static V ReadV(const std::uint8_t* p)
    {
        return V{ReadFloat(p),ReadFloat(p+4),ReadFloat(p+8)};
    }
};
} // namespace YQ
