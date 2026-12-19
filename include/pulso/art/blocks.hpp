// SPDX-License-Identifier: MIT
#ifndef PULSO_ART_BLOCKS_HPP
#define PULSO_ART_BLOCKS_HPP
#include "rack.hpp"

namespace pulso::art::blocks {
// The instrument resolves its material catalog before building a frame.
enum class Finish { Grain, Satin, Metal, Crystal, Mineral };
// Normalized coordinates. On a rod, Y wraps around the outside with its
// seam underneath. On a block it runs from the front to the rear of the lid.
struct Target {bool enabled=false;float x=.5f,y=.5f;};
struct Pose {
    Target preview{},impact{};
    int layout=0,standType=0,mount=0,mic=0;
    bool exploded=false;
    float dent=0,asym=0;
    const Pose* group=nullptr;
    int selected=0,count=4;
    bool striker=true;
    float micDistance=30,micAngle=0;
    int mode=1,metal=0,stick=0,kind=0;
    unsigned paint=0xa96644, strikerColor=0xeac48a;
    Finish surface=Finish::Grain, strikerSurface=Finish::Grain;
    bool matchStriker=true;
    unsigned heat=0;
    float hand=50,length=1,width=1,depth=1,diameter=1,thickness=1,wear=0,scuff=0;
    static constexpr float initialYaw=-.28f,initialPitch=.41f;
    float yaw=initialYaw, pitch=initialPitch, zoom=1.f, hit=0, position=.27f, angle=0;
    void resetView(){pan={};yaw=initialYaw;pitch=initialPitch;zoom=1.f;}
    bool vibrate=true;
    float waveAge=0,wavePower=0,ringEnergy=0;
    float pitchRatio=1,decayRatio=1;
    float hardness=.72f,grip=0,level=0,hz=540,decay=.65f,vibration=0,flash=0;
    void response(unsigned code){
        hardness=(code&255)/255.f;grip=((code>>8)&255)/255.f;level=(code>>16)*.05f-6;
    }
    void ring(unsigned code){hz=code&1023;decay=(code>>10)*.1f;}
    void contact(unsigned code){
        position=float((code>>11)&127)/127;
        angle=(float(code>>18)*2-15)*.017453293f;
    }
    float lip=0,slide=0,aperture=.5f;
    bool body=false,bloom=false;
    Pan pan{};
    PickupPose pickup[2]{};
};

inline void swing(Pose& p,float t,float velocity,bool muted,bool choke){
    detail::swing(p,t,velocity,muted,choke);
}

struct Mesh : detail::RackMesh<Mesh, Pose> {
    bool capture=false;
    struct Patch {std::size_t first;int part;Target corners[4];};
    std::vector<Patch> patches;
    int part=0;
    // Once a caller has the patch, interpolation is constant time. The
    // same perspective correction serves individual picks and UV overlays.
    Target sample(const Patch& patch,std::size_t first,float u,float v)const{
        int k=first==patch.first?1:2;
        auto a=patch.corners[0],b=patch.corners[k],c=patch.corners[k+1];
        // Undo the camera projection before interpolating shaft or lid coordinates.
        auto w=[&](int j){return 1.f/(1.f-.035f*(.5f-triangles[first+j].z)/.066f);};
        float l=(1-u-v)*w(0),m=u*w(1),n=v*w(2);
        auto mix=[&](float x,float y,float z){
            return std::clamp((l*x+m*y+n*z)/(l+m+n),0.f,1.f);
        };
        return {true,mix(a.x,b.x,c.x),mix(a.y,b.y,c.y)};
    }
    int locate(std::size_t first,float u,float v,Target& out)const{
        for(auto& patch:patches){
            if(first!=patch.first&&first!=patch.first+3)continue;
            out=sample(patch,first,u,v);
            return patch.part;
        }
        return -1;
    }
    Vertex point(float x,float y,float z,float,float,float,int){
        x+=offsetX;y+=offsetY;
        float c=cosf(pose.yaw),s=sinf(pose.yaw);
        float u=x*c+z*s,v=z*c-x*s;
        float a=cosf(pose.pitch),b=sinf(pose.pitch);
        float h=y*a-v*b,d=y*b+v*a;
        float fit=rack?std::min(1.22f,4.1f/pose.count):1.f;
        float scale=pose.zoom*(rack?61.f*fit:84.f)/(1-.035f*d*fit);
        return {u*scale,(h+(rack?.26f:-.03f))*scale,.5f-d*.066f*fit,0xff000000};
    }
    static constexpr float micRail=-1.67f;
    void build(Pose p){
        projectFrame(p);
        p.pan.apply(triangles);
    }
    void projectFrame(Pose p){
        patches.clear();part=p.selected;
        triangles.clear();rack=p.group!=nullptr;offsetX=offsetY=0;
        if(!rack){single(p);return;}
        if(p.count<1 || p.count>int(std::size(ranges)))return;
        pose=p;
        const float length=std::max(1.f,p.count*1.1f-.22f);
        for(float y:{-.61f,micRail})
            tube({-length,y,-.48f},{length,y,-.48f},y==micRail?.042f:.066f);
        for(float side:{-1.f,1.f}){
            float x=side*length*.77f;
            tube({x,-.53f,-.48f},{x,-2.1f,-.48f},.052f);
            tube({x,-1.24f,-.48f},{x,-2.12f,-.48f},.075f,1);
            for(float y:{-.61f,-1.24f,micRail}){
                tube({x,y-.065f,-.48f},{x,y+.065f,-.48f},.115f,1);
                tube({x,y,-.48f},{x+.16f,y,-.48f},.032f);
            }
            for(float z:{-.97f,.97f}){
                Vec a{x,-1.79f,-.48f},b{x+side*.34f,-2.36f,z-.48f};
                tube(a,b,.064f);tube(b,b+(a-b)*.17f,.085f,1);
            }
        }
        for(int b=0;b<p.count;b++){
            Pose q=p.group[b];q.yaw=p.yaw;q.pitch=p.pitch;q.zoom=p.zoom;q.count=p.count;
            pose=q;offsetX=(b-(p.count-1)*.5f)*2.2f;
            offsetY=.17f+(q.layout==1?(b%2?.2f:-.2f):q.layout==2?.28f*fabsf(offsetX)/length:0);
            float y=-.61f-offsetY;
            tube({0,y,-.48f},{0,y,0},.055f);
            tube({0,y,-.48f},{0,y,-.26f},.107f,b==p.selected?2:1);
            tube({0,y,0},{0,-q.depth-.08f,0},q.mount==2?.018f:.045f);
            float span=q.length*(q.kind<=1?.55f:.45f);
            float top=-q.depth-.1f;
            tube({-span,top,0},{span,top,0},.038f,1);
            for(float x:{-span,span})tube({x,top-.03f,0},{x,top+.106f,0},.066f,1);
            std::size_t begin=triangles.size();
            part=b;single(q);
            ranges[b]={begin,lipBegin,lipEnd,markerBegin,markerEnd,micBegin,triangles.size(),q.body};
        }
    }
    void microphone(){
        micBegin=triangles.size();
        capsuleMesh(pose.pickup[0]);
        if(pose.pickup[1].active)capsuleMesh(pose.pickup[1]);
    }
    void capsuleMesh(const PickupPose& mic){
        // Offset the capsule toward the player, below the opening and
        // outside the striking path. Compress long distances for display.
        Vec target{-.14f,-.12f,pose.width*.74f};
        Vec radial=Vec{-.41f,-.67f,.63f}.unit();
        Vec tangent=radial.cross({0,0,1}).unit();
        float angle=pose.micAngle*.017453293f;
        Vec axis=radial*cosf(angle)+tangent*sinf(angle);
        Vec across=tangent*cosf(angle)-radial*sinf(angle);
        Vec normal=axis.cross(across);
        float distance=(pose.exploded?.72f:.29f)+.245f*logf(pose.micDistance/3.f);
        Vec capsule=target+radial*distance;
        int model=pose.mic;
        if(mic.active){
            capsule=mic.position;axis=mic.axis;across=mic.across;
            pickupLobe(*this,mic,capsule,1.25f,&mic!=pose.pickup,[&](Vec3 v){return point(v.x,v.y,v.z,0,0,0,3);});
            normal=axis.cross(across);model=mic.model;
        }
        if(rack){
            Vec clip=capsule+axis*.48f;
            float mount=micRail-offsetY;
            Vec elbow{clip.x,mount,clip.z};
            tube({-.09f,mount,-.48f},{.09f,mount,-.48f},.078f,1);
            tube({0,mount,-.48f},elbow,.033f,1);
            tube(elbow,clip,.037f,1);
            tube(elbow,elbow+Vec{0,0,.13f},.06f,1);
            tube(clip-axis*.045f,clip+axis*.045f,.105f,1);
        }
        float cy=cosf(pose.yaw),sy=sinf(pose.yaw);
        float cp=cosf(pose.pitch),sp=sinf(pose.pitch);
        enum Surface { grille,chrome,paint,band,rubber };
        struct Ring {float t,r;Surface finish;};
        // Lathed capsule, polished retaining rings, tapered barrel and cable boot.
        constexpr Ring profile[]={
            {0,0,grille},{.007f,.055f,grille},{.026f,.098f,grille},
            {.052f,.124f,grille},{.085f,.137f,grille},{.111f,.14f,chrome},
            {.115f,.145f,chrome},{.135f,.145f,chrome},{.139f,.14f,grille},
            {.17f,.136f,grille},{.201f,.122f,grille},{.219f,.102f,paint},
            {.229f,.112f,paint},{.252f,.112f,band},{.267f,.112f,paint},
            {.28f,.108f,paint},{.31f,.095f,paint},{.641f,.072f,chrome},
            {.653f,.073f,paint},{.674f,.071f,paint},{.684f,.059f,rubber},
            {.69f,.044f,rubber},{.751f,.037f,rubber},{.766f,.021f,rubber},
            {.79f,.018f,rubber},{.79f,0,rubber}
        };
        int sides=rack?14:24;
        for(unsigned j=1;j<std::size(profile);j++){
            auto l=profile[j-1],r=profile[j];
            float slope=atan2f(l.r-r.r,r.t-l.t);
            float axial=sinf(slope),radial=cosf(slope);
            auto vertex=[&](Ring q,int i){
                float f=i*6.2831853f/sides;
                float u=cosf(f),v=sinf(f);
                Vec outward=across*u+normal*v;
                Vec pos=capsule+axis*q.t+outward*(q.r*(model==2?.74f:model==3?1.16f:1.f));
                Vertex result=point(pos.x,pos.y,pos.z,0,0,0,3);
                Vec n=axis*axial+outward*radial;
                float nx=n.x,ny=n.y,nz=n.z;
                float dx=nx*cy+nz*sy,dz=nz*cy-nx*sy;
                float light=std::clamp(.37f-.44f*dx+.5f*(cp*ny-sp*dz)+.4f*(sp*ny+cp*dz),0.f,1.f);
                float shine=powf(light,12);
                float value=18+48*light+26*shine;
                switch(l.finish){
                case grille:value=23+light*(((i+j)&1)?72:26)+22*shine;break;
                case chrome:value=32+92*light+110*shine;break;
                case rubber:value=12+24*light;break;
                case band:value=125+128*light;break;
                case paint:break;
                }
                bool gold=l.finish==band;
                result.color=0xff000000u|byte(value*(gold?1:.93f))|
                    (byte(value*(gold?.66f:1))<<8)|(byte(value*(gold?.32f:1.09f))<<16);
                return result;
            };
            for(int i=0;i<sides;i++)
                quad(vertex(l,i),vertex(l,i+1),vertex(r,i+1),vertex(r,i));
        }
        // Route a flexible lead away from the instrument with a tangent at the boot.
        Vec boot=capsule+axis*.78f,prev=boot;
        Vec end=rack?Vec{0,micRail-offsetY,-.48f}:Vec{-3.6f,-3.2f,0};
        for(int i=1;i<=8;i++){
            float t=i/8.f;
            Vec next=boot+(end-boot)*(t*t)+axis*(1.05f*t*(1-t));
            tube(prev,next,.018f,1);prev=next;
        }
    }
    Vertex finish(Vec pos,Vec n,unsigned rgb,float tint=1,Finish surface=Finish::Grain){
        float h=std::clamp(.78f*n.y-.36f*n.x+.49f*n.z,-1.f,1.f);
        float light=.56f+.46f*h+.12f*fabsf(n.z);
        float shine=38*powf(std::max(0.f,.61f*n.y-.28f*n.x+.74f*n.z),16);
        if(surface==Finish::Metal){
            float reflection=.8f*n.y+.6f*n.z;
            light=.49f+.36f*h+.19f*cosf(11*reflection);
            shine=2.3f*shine+94*powf(std::max(0.f,reflection),34);
        }else if(surface==Finish::Crystal){
            float rim=1-std::abs(n.z);
            light=.36f+.36f*h+.28f*rim;
            shine=2.8f*shine+96*rim*rim*rim;
        }else if(surface==Finish::Mineral){
            light+=.07f*sinf(161*pos.x+43*pos.y)*cosf(81*pos.z);
            shine*=.38f;
        }else if(surface==Finish::Grain){
            float grain=123*pos.y+35*pos.z+2*sinf(6*pos.x+13*pos.y);
            light+=.057f*sinf(grain)+.038f*sinf(grain*3.6f+2*pos.x)+.046f*cosf(52*pos.z+5*pos.x);
            shine*=.7f;
        }
        float value=light*tint;
        auto v=point(pos.x,pos.y,pos.z,0,0,0,3);
        float r=rgb>>16,g=rgb>>8&255,b=rgb&255;
        if(pose.mode==2){
            float power=0;
            for(int i=0;i<4;i++)power+=((pose.heat>>(6*i))&63)*fabsf(sinf(pos.x*3*(i+1)+pos.y*(i+1)));
            r=41+power*2;g=96+power;b=186-power*.8f;
        }
        v.color=0xff000000u|byte(value*r+shine)|(byte(value*g+shine)<<8)|(byte(value*b+shine)<<16);
        return v;
    }
    // Turn a profile around an arbitrary axis. End-grain disks and the
    // bore occlude the far wall but are outside the working surface.
    void turned(Vec a,Vec b,float radius,unsigned colour,float bore=0,bool receiver=false,Finish surface=Finish::Grain){
        Vec u=(b-a).unit(),v=u.cross({0,0,1}).unit(),w=u.cross(v);
        int sides=rack?14:28;
        auto join=[&](float t,float r,float tt,float rr,float shade){
            auto make=[&](float f,float h,int j){
                float phi=6.2831853f*j/sides;
                Vec side=v*cosf(phi)+w*sinf(phi);
                Vec norm=(side*(tt-t)-u*((rr-r)*.44f)).unit();
                Vec p=a+(b-a)*f+side*(h*radius);
                if(receiver){
                    p.y+=pose.vibration*cosf(6.28f*f);
                    p.z*=pose.width/pose.depth;
                }
                return finish(p,norm,colour,shade,surface);
            };
            for(int j=0;j<sides;j++){
                if(capture&&receiver&&r==1&&rr==1){
                    auto uv=[&](float f,int n){return Target{true,(f-.016f)/.968f,float(n)/sides};};
                    patches.push_back({triangles.size(),part,{uv(t,j),uv(tt,j),uv(tt,j+1),uv(t,j+1)}});
                }
                quad(make(t,r,j),make(tt,rr,j),make(tt,rr,j+1),make(t,r,j+1));
            }
        };
        if(bore>0)join(1,bore,0,bore,.28f);
        join(0,bore,0,.82f,.77f);join(1,.82f,1,bore,.77f);
        join(0,.82f,.016f,1,1);join(.984f,1,1,.82f,1);
        join(.016f,1,.19f,1,1);join(.81f,1,.984f,1,1);
        if(receiver)lipBegin=triangles.size();
        int steps=rack?5:12;
        for(int j=0;j<steps;j++)
            join(.19f+.62f*j/steps,1,.19f+.62f*(j+1)/steps,1,1-pose.wear*.002f);
        if(receiver)lipEnd=triangles.size();
    }
    void block(){
        const float l=pose.length,d=pose.depth,w=pose.width;
        const bool bowl=pose.kind==4;
        // Rounded-rectangle sections with a recessed dark slot. The two
        // tongues are separate solids, opening up in the exploded view.
        int sides=bowl?24:16;
        float cut=d*std::clamp(.17f+.25f*pose.aperture-pose.thickness*.01f,.05f,.32f);
        auto layer=[&](float y,float radius,float yy,float rr,float tint){
            auto vertex=[&](float h,float s,int j){
                float t=6.2831853f*j/sides+.19635f;
                auto round=[&](float x){return bowl?x:std::copysign(powf(std::abs(x),.17f),x);};
                float x=l*s*round(cosf(t)),z=w*s*round(sinf(t));
                float top=h+(h>0?pose.vibration*(1-x*x/l/l):0);
                top+=(pose.exploded?(h>0?.18f:-.18f):0)+pose.asym*.04f*x;
                if(h>0)top-=.066f*pose.dent*expf(-9*x*x);
                auto normal=Vec{cosf(t)*(yy-y),-(rr-radius)*d,sinf(t)*(yy-y)}.unit();
                return finish({x,top,z},normal,pose.paint,tint,pose.surface);
            };
            for(int j=0;j<sides;j++){
                if(capture&&y==d&&yy==d){
                    auto uv=[&](float r,int n){
                        float t=6.2831853f*n/sides+.19635f;
                        auto f=[&](float v){return bowl?v:std::copysign(powf(fabsf(v),.17f),v);};
                        float scale=.5f*r/(bowl?.68f:.93f);
                        return Target{true,.5f+scale*f(cosf(t)),.5f-scale*f(sinf(t))};
                    };
                    patches.push_back({triangles.size(),part,
                        {uv(radius,j),uv(radius,j+1),uv(rr,j+1),uv(rr,j)}});
                }
                quad(vertex(y,radius,j),vertex(y,radius,j+1),vertex(yy,rr,j+1),vertex(yy,rr,j));
            }
        };
        float foot=bowl?.33f:.91f;
        layer(-d,0,-d,foot,.85f);
        layer(-d,foot,-d*.79f,bowl?.73f:.99f,1);
        layer(-d*.79f,bowl?.73f:.99f,-cut,1,1);
        layer(-cut,1,-cut,.75f,.35f);
        layer(-cut,.75f,cut,.75f,.18f);
        layer(cut,.75f,cut,1,.4f);
        layer(cut,1,d*.8f,bowl?.92f:1,1);
        layer(d*.8f,bowl?.92f:1,d,bowl?.68f:.93f,1);
        lipBegin=triangles.size();
        for(int j=0;j<5;j++){
            float span=bowl?.68f:.93f;
            layer(d,span*(5-j)/5,d,span*(4-j)/5,1-pose.wear*.002f);
        }
        lipEnd=triangles.size();
        if(!bowl)for(float side:{-1.f,1.f}){
            float x=side*.87f*l;
            tube({x,d*.43f,0},{x,d+.01f,0},.035f,1);
        }
    }
    struct Site {Vec center,normal;};
    Site site(Target t)const{
        const auto& p=pose;
        float x=2*t.x-1;
        if(p.kind<=1){
            float a=6.2831853f*(t.y-.5f),c=cosf(a),s=sinf(a);
            x*=.968f;
            return {{x*p.length,c*p.depth-p.vibration*cosf(3.141593f*x),s*p.width},
                    Vec{0,c*p.width,s*p.depth}.unit()};
        }
        float z=1-2*t.y,k=p.kind==4?2.f:1.f/.17f;
        float scale=(p.kind==4?.68f:.93f)/std::max(1.f,powf(powf(fabsf(x),k)+powf(fabsf(z),k),1/k));
        x*=scale;
        float h=p.depth+(p.exploded?.18f:0)+p.vibration*(1-x*x)+p.asym*.04f*x*p.length
                -.066f*p.dent*expf(-9*x*x*p.length*p.length);
        return {{x*p.length,h,z*scale*p.width},{0,1,0}};
    }
    void single(Pose p){
        pose=p;
        bool bar=p.kind<=1;
        if(bar){
            float hole=p.kind==1?std::clamp(1.f-p.thickness/(95*p.depth),.22f,.78f):0;
            turned({-p.length,0,0},{p.length,0,0},p.depth,p.paint,hole,true,p.surface);
        }else block();
        float hitX=(p.body?.92f-.32f*p.position:.76f*p.position);
        hitX+=p.lip*(.89f-hitX);
        float x=hitX*p.length;
        float h=p.depth+(p.exploded&&!bar?.18f:0)+p.vibration*(bar?-cosf(3.14f*hitX):1-hitX*hitX);
        float z=p.kind==5?.32f*p.width:0.f;
        Vec normal{0,1,0};
        if(p.impact.enabled){
            auto hit=site(p.impact);
            x=hit.center.x;h=hit.center.y;z=hit.center.z;normal=hit.normal;
        }
        auto orient=[](Vec v,Vec n){return Vec{v.x,n.y*v.y-n.z*v.z,n.z*v.y+n.y*v.z};};
        markerBegin=triangles.size();
        if(p.preview.enabled&&!capture){
            auto aim=site(p.preview);
            auto draw=[&](int j,float r){
                float a=j*.2617994f;
                Vec t=aim.center+orient({r*cosf(a),.014f,r*sinf(a)},aim.normal);
                auto v=point(t.x,t.y,t.z,0,0,0,3);
                v.color=0xffc7e052;
                return v;
            };
            for(int j=0;j<24;j++)quad(draw(j,.053f),draw(j+1,.053f),draw(j+1,.089f),draw(j,.089f));
        }
        if(!capture&&(p.mode==1||p.mode==3)&&p.flash>.01f){
            for(int k=0;k<3;k++){
                auto mark=[&](int j,float edge){
                    float a=j*.2617994f,r=.08f+.09f*k+p.waveAge*1.53f+edge;
                    auto q=orient({r*cosf(a),.018f+.055f*sinf(18*r-35*p.waveAge)*p.flash,r*sinf(a)},normal);
                    auto v=point(x+q.x,h+q.y,z+q.z,0,0,0,3);
                    v.color=0xff000000u|byte(255*p.flash)|(byte((226-34*k)*p.flash)<<8)|(byte(96*p.flash)<<16);
                    return v;
                };
                for(int j=0;j<24;j++)quad(mark(j,0),mark(j+1,0),mark(j+1,.021f*p.flash),mark(j,.021f*p.flash));
            }
        }
        markerEnd=triangles.size();
        if(p.striker&&!capture){
            float lift=1-p.hit,rad=(bar&&p.kind==0?p.depth:.101f)*p.diameter;
            Vec contact=Vec{x-.24f*lift+p.slide*.23f*lift,h,z}+normal*(lift*.45f+rad);
            Vec direction=Vec{.46f+.25f*p.slide,.06f+.59f*lift+.39f*p.angle,-.87f}.unit();
            direction=orient(direction,normal);
            unsigned color=bar&&p.matchStriker?p.paint:p.strikerColor;
            if(bar){
                Vec start=contact-direction*(.52f*p.length),end=contact+direction*(1.36f*p.length);
                turned(start,end,rad,color,0,false,p.strikerSurface);
                for(float t:{.81f,.85f}){
                    Vec band=start+(end-start)*t;
                    tube(band,band+direction*.017f,rad*1.018f,2);
                }
            }
            else{
                turned(contact,contact+direction*1.96f,rad*.47f,0xdfa767);
                turned(contact-direction*.092f,contact+direction*.092f,rad,color,0,false,p.strikerSurface);
                auto start=contact+direction*1.37f;
                tube(start,start+direction*.49f,rad*.55f,1);
                tube(start,start+direction*.032f,rad*.59f,2);
            }
        }
        microphone();
    }
};
} // namespace pulso::art::blocks

#endif // PULSO_ART_BLOCKS_HPP
