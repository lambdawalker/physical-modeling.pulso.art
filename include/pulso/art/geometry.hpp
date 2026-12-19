// SPDX-License-Identifier: MIT
#ifndef PULSO_ART_GEOMETRY_HPP
#define PULSO_ART_GEOMETRY_HPP
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

namespace pulso::art {
// The editors and Common's picker share this centered, y-up viewport.
// Each three consecutive vertices form one projected triangle. Color is ABGR.
inline constexpr int W = 604, H = 376;
struct Vertex {
    float x, y, z;
    std::uint32_t color;
};
static_assert(sizeof(Vertex) == 16);

// Logical viewport offsets apply to the final projection, so renderers,
// hit regions and target overlays stay in the same coordinate system.
struct Pan {
    float x=0,y=0;
    void apply(std::vector<Vertex>& vertices)const{
        if(x||y)for(auto& v:vertices){v.x+=x;v.y+=y;}
    }
};
struct Vec3 {
    float x, y, z;
    Vec3 operator+(Vec3 b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec3 operator*(float k) const { return {x*k, y*k, z*k}; }
    Vec3 cross(Vec3 b) const { return {y*b.z-z*b.y, z*b.x-x*b.z, x*b.y-y*b.x}; }
    Vec3 unit() const { return *this * (1/std::sqrt(x*x+y*y+z*z+1e-12f)); }
};
// Supplied by an editor in the local frame of the resonator. Clearances
// are compressed for display only. This type has no audio dependencies.
struct PickupPose {
    bool active=false;
    Vec3 position{},axis{},across{};
    int model=0;
    int pattern=0; // hidden, omni, cardioid, supercardioid, figure of eight
};

// Use the same first-order amplitude law as the capsule. The negative
// lobe has opposite polarity. Alpha 48 identifies a non-pickable overlay.
template<class Mesh, class Project>
void pickupLobe(Mesh& mesh,const PickupPose& mic,Vec3 center,float span,bool second,Project project){
    if(mic.pattern<1||mic.pattern>4)return;
    constexpr float fraction[]={0,0,.5f,.63f,1};
    const auto front=mic.axis.unit()*-1.f,side=mic.across.unit(),up=front.cross(side).unit();
    const float k=fraction[mic.pattern];
    auto node=[&](int i,int j){
        const float t=3.14159265f*i/14, a=6.2831853f*j/24;
        float gain=1-k+k*cosf(t);
        auto direction=front*cosf(t)+(side*cosf(a)+up*sinf(a))*sinf(t);
        auto v=project(center+direction*(span*fabsf(gain)));
        v.color=gain<0?0x30ff8aab:second?0x30c4df56:0x3068b1fb;
        return v;
    };
    for(int i=0;i<14;i++)for(int j=0;j<24;j++)
        mesh.quad(node(i,j),node(i+1,j),node(i+1,j+1),node(i,j+1));
}
} // namespace pulso::art

#endif // PULSO_ART_GEOMETRY_HPP
