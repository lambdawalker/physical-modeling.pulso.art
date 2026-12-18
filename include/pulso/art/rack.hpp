// SPDX-License-Identifier: MIT
#ifndef PULSO_ART_RACK_HPP
#define PULSO_ART_RACK_HPP
#include "geometry.hpp"

namespace pulso::art::detail {
// A fast approach, a brief contact frame and a damped return.
// Evaluate from elapsed time so the trajectory is independent of frame rate.
template<class Pose>
inline void swing(Pose& p,float t,float velocity,bool muted,bool choke){
    p.hit=p.flash=p.vibration=p.wavePower=p.waveAge=p.ringEnergy=0;
    if(choke)return;
    if(p.mode==3)t*=.32f;
    float energy=std::clamp(velocity*powf(10,p.level/20.f),0.f,1.25f);
    float attack=.052f-.022f*std::min(1.f,energy);
    float release=attack+.023f+.022f*(1-p.hardness);
    if(t<attack){
        float u=t/attack;
        p.hit=u*u*(2-u);
    }else{
        float age=t-attack;
        float loss=6.91f/std::max(.04f,p.decay*p.decayRatio)+46*p.grip*p.grip+(muted&&!p.bloom?60:0);
        float envelope=energy*expf(-age*loss);
        // Time-stretch the visible wave so its individual crests remain legible.
        p.waveAge=age;
        p.wavePower=std::min(1.f,energy*1.24f)*expf(-age*(2.f+.20f*loss))
                    *std::clamp((.46f-age)*10,0.f,1.f);
        p.flash=std::min(1.f,energy*1.5f)*std::clamp(1.f-age/(muted?.145f:.23f),0.f,1.f);
        // Slow visual proxy for the much faster shell vibration.
        if(p.vibrate){
            p.ringEnergy=envelope;
            float phase=age*std::clamp(22.f+.032f*p.hz*p.pitchRatio,25.f,62.f);
            float wave=.78f*sinf(phase)+.22f*sinf(phase*1.49f);
            p.vibration=(p.mode==3?.145f:.064f)*envelope*wave*(p.body?.68f:1.f)*cosf(p.angle);
        }
        float u=std::clamp((t-release)/(.18f+.12f*energy),0.f,1.f);
        float rebound=(muted?1.6f:2.6f)+1.8f*p.hardness*energy;
        p.hit=(1-u)*(1-u)*(1-rebound*u);
    }
}

// Keep hit indices in the same units as triangles (first vertex per face).
// Each model supplies point() for its own projection and surface shading.
template<class Model, class Pose>
struct RackMesh {
    std::vector<Vertex> triangles;
    Pose pose;
    bool rack=false;
    float offsetX=0,offsetY=0;
    struct Range{std::size_t start,lip,end,marker,stop,mic,finish;bool body;} ranges[13];
    std::size_t micBegin=0,lipBegin=0,lipEnd=0,markerBegin=0,markerEnd=0;
    int articulation(std::size_t i)const{
        if(rack){
            for(int b=0;b<pose.count;b++){
                const auto& r=ranges[b];
                if(i>=r.mic&&i<r.finish)return 100+b;
                if(i>=r.start&&i<r.mic)
                    return b*5+((i>=r.lip&&i<r.end)||(i>=r.marker&&i<r.stop&&!r.body)?0:2);
            }
            return -1;
        }
        if(i>=micBegin)return 100+pose.selected;
        return (i>=lipBegin&&i<lipEnd)||(i>=markerBegin&&i<markerEnd&&!pose.body)?0:2;
    }
    static unsigned byte(float x){return unsigned(std::clamp(x,0.f,255.f));}
    void quad(Vertex a,Vertex b,Vertex c,Vertex d){
        triangles.insert(triangles.end(),{a,b,c,a,c,d});
    }
    using Vec = Vec3;
    void tube(Vec from,Vec to,float radius,int finish=0){
        Vec axis=(to-from).unit();
        Vec u=axis.cross(fabsf(axis.x)<.85f?Vec{1,0,0}:Vec{0,1,0}).unit(),v=axis.cross(u);
        auto side=[&](Vec center,int j){
            float a=j*.62831853f;
            Vec n=u*cosf(a)+v*sinf(a),q=center+n*radius;
            auto vert=static_cast<Model*>(this)->point(q.x,q.y,q.z,0,0,0,3);
            float light=std::clamp(.46f-.36f*n.x+.43f*n.y+.45f*n.z,0.f,1.f);
            float specular=powf(std::max(0.f,1-std::abs(light-.86f)*4),3);
            float k=finish==1?16+32*light+68*specular:finish==2?174+81*light:
                    12+46*light+190*specular+158*powf(light,28);
            vert.color=0xff000000|byte(k)|(byte(k*(finish==2?.65f:1.04f))<<8)|(byte(k*(finish==2?.35f:1.09f))<<16);
            return vert;
        };
        for(int j=0;j<10;j++)quad(side(from,j),side(to,j),side(to,j+1),side(from,j+1));
    }
};
} // namespace pulso::art::detail

#endif // PULSO_ART_RACK_HPP
