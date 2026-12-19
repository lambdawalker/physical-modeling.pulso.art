// SPDX-License-Identifier: MIT
#ifndef PULSO_ART_CONGAS_HPP
#define PULSO_ART_CONGAS_HPP
#include "hand_drum.hpp"

namespace pulso::art::congas {
struct Instrument {
    PickupPose pickup[2]{};
    float r=1,h=5,belly=1.15,force=0,time=10,pos=.6,tilt=.25,dist=20,axis=20;
    float hz=249,decay=.62,pressure=0,cup=.45,span=.5;
    unsigned rgb=0xdf8836;
    int art=0,wood=0,skin=0,mic=0;
    bool left=false;
    detail::ContactPoint strike{},preview{},rest{};
    float rotation=0,spread=.38f;
};
struct Pose {
    Instrument drums[7];
    int count=3,selected=0,mode=0;
    float yaw=-.08f,pitch=.47f,zoom=1;
    bool vibrate=true,focus=false,hands=true,mics=true;
    void resetView(){pan={};yaw=-.08f;pitch=.47f;zoom=1;}
    Pan pan{};
    bool idleTarget=true;
};

struct Mesh : detail::HandDrumMesh {
    void drum(const Pose& view,int index){
        auto& d=view.drums[index];
        float r=d.r,h=d.h;
        int n=view.count>4&&!view.focus?32:48;
        bool chosen=index==view.selected;
        unsigned chrome=0xb9c1ca,brass=0xd7a565;
        unsigned body=view.mode==2?0x276779:d.rgb;
        float t=d.time*(view.mode==3?.34f:1);
        float age=std::max(0.f,t-.029f);
        float damping=5.8f/std::max(.21f,d.decay)+d.pressure*18;
        if(d.art==3||d.art==5||d.art==12)damping+=14;
        float strike=t<.029f||d.art==9?0:d.force*expf(-age*damping);
        float travel=age*std::clamp(4.6f*sqrtf(d.hz/250),2.5f,8.f);
        tag=index*12+8;
        // Turned staves, broad shoulder, curved belly and open tapered foot.
        float foot=r*(d.wood==4?.91f:.685f);
        auto radius=[&](float u){
            float bottom=foot+(r-foot)*u;
            return bottom+r*(d.belly-.87f)*sinf(u*3.14159265f)*(.32f+1.11f*u);
        };
        int sections=d.wood==4?4:16;
        for(int i=0;i<n;i++){
            float a=tau*i/n,b=tau*(i+1)/n;
            float grain=(d.wood==2?.012f:.046f)*sinf((i/2)*72.4f);
            auto node=[&](int j,float angle){
                float u=float(j)/sections;
                float lightness=light(angle)*(.69f+.42f*u)+grain+.025f*sinf(i*16+j*.97f);
                float seam=(i%2==0&&angle==a)?.86f:1;
                float flash=shine(angle)*(d.wood==2?112:60)*sinf(u*3.14159265f);
                return point(polar(radius(u),angle,(u-1)*h),color(body,lightness*seam,flash));
            };
            for(int j=0;j<sections;j++){
                wrap(index,3,i,n,float(j)/sections,float(j+1)/sections);
                quad(node(j,a),node(j,b),node(j+1,b),node(j+1,a));
            }
        }
        band(-h,-h+.10f,foot+.025f,foot+.035f,0x20252a,.15f,n);
        band(-h+.10f,-h+.13f,foot+.035f,foot+.03f,chrome,.8f,n);
        if(h>2){
            for(float u:{.24f,.78f})band((u-1)*h,(u-1)*h+.042f,radius(u)+.018f,radius(u)+.024f,d.wood==1?brass:0x754529,.35,n);
        }
        band(-.20f,-.10f,r*1.058f,r*1.075f,chrome,1,n,index);
        band(-.10f,-.04f,r*1.075f,r*1.035f,chrome,1.35f,n,index);
        band(-.04f,-.016f,r*1.035f,r*.985f,chosen?0xeab05b:0xada59a,.54f,n,index);
        for(int j=0;j<6;j++){
            float theta=tau*(j+.5f)/6,k=std::min(.255f,1.1f/h);
            V a=polar(r*1.088f,theta,-.115f),b=polar(radius(1-k)+.088f,theta,-h*k);
            tube(a,b,.029f,.04f,chrome);
            tube(polar(r,theta,-.128f),a,.082f,.075f,chrome);
            tube(b,b+V{0,.185f,0},.068f,.081f,chrome,6);
            tube(b,b+V{0,-.129f,0},.064f,.06f,brass,6);
            tube(b,polar(radius(1-k)-.086f,theta,-h*k),.082f,.134f,0x828994);
        }
        // Thin tensioned head, hit-dependent travel and damped radial motion.
        float dx=d.pos*(d.left?-.45f:.45f),dz=d.pos*.89f;
        if(d.strike.area==1){dx=d.strike.x;dz=-d.strike.y;}
        else if(d.strike.area){
            float a=tau*(.75f-d.strike.x);
            dx=cosf(a);dz=sinf(a);
            if(d.strike.area==3)strike*=.16f;
        }
        int rings=strike>.004f?16:7;
        auto head=[&](int j,int i){
            float u=float(j)/rings,angle=tau*i/n;
            float x=u*cosf(angle),z=u*sinf(angle),dist=std::hypot(x-dx,z-dz);
            float wave=std::sin(19*dist-travel*16)*expf(-5*fabsf(dist-travel));
            float ripple=view.vibrate?strike*(1-u*u)*(.23f*wave+.05f*sinf(33*t)*cosf(5*u)):0;
            float texture=.03f*sinf(31*x+55*z)+.022f*sinf(51*x-39*z);
            float shade=1.f-u*u*.17f-.06f*x+texture;
            float glow=strike*std::max(0.f,1-7*dist);
            unsigned base=d.skin==2?0xece7d9:d.skin==1?0xc79260:0xf2ce96;
            if(view.mode==2){base=0x4ecac8;shade=.46f+.3f*std::cos(7*u)+.33f*glow;}
            if(view.mode==1&&dist<.18f&&chosen)base=0xf78c36;
            return point({x*r,.009f+ripple,z*r},color(base,shade,95*glow+wave*strike*68));
        };
        std::array<Vertex,49> prev{},row{};
        for(int j=0;j<=rings;j++){
            tag=index*12+(j<=rings*.38?4:j>=rings*.91?8:0);
            for(int i=0;i<=n;i++){
                row[i]=head(j,i);
                if(j&&i){
                    if(capture){
                        auto uv=[&](int ring,int k){
                            float radius=float(ring)/rings;
                            return UV{radius*cosf(tau*k/n),-radius*sinf(tau*k/n)};
                        };
                        patch(index,1,uv(j-1,i-1),uv(j-1,i),uv(j,i),uv(j,i-1));
                    }
                    quad(prev[i-1],prev[i],row[i],row[i-1]);
                }
            }
            prev=row;
        }
        tag=index*12;
        V impact{r*dx,.036f,r*dz};
        auto target=[&](detail::ContactPoint p,unsigned rgb,float size){
            V center{r*p.x,.046f,-r*p.y},u{1,0,0},v{0,0,1};
            if(p.area>1){
                float a=tau*(.75f-p.x);
                float y=p.area==2?(p.y-1)*.21f:(p.y-1)*h;
                center=polar(p.area==2?r+.081f:radius(p.y)+.034f,a,y);
                u={-sinf(a),0,cosf(a)};v={0,1,0};
            }
            marker(center,u,v,size,rgb);
            return center;
        };
        if(d.preview.area)target(d.preview,0x56dfc4,.105f);
        if(d.rest.area)target(d.rest,0xb492fa,.071f);
        if(d.strike.area)impact=target(d.strike,0xffb269,.065f+.12f*strike);
        else if(!capture&&!d.preview.area&&(strike>.025f||(chosen&&view.idleTarget))){
            float rad=(.12f+.07f*d.span+.47f*strike)*r;
            impact.y+=.082f*strike;
            for(int j=0;j<24;j++){
                auto dot=[&](int k,float radius){return point(impact+polar(radius,tau*k/24,0),
                    color(strike>.025f?0xfff4ba:0x7d4725,1));};
                quad(dot(j,rad),dot(j+1,rad),dot(j+1,rad+.042f),dot(j,rad+.042f));
            }
        }
        if(view.mics)for(auto& mic:d.pickup){
            if(&mic!=d.pickup&&!mic.active)continue;
            tag=100+index;
            float tilt=d.axis*.0174533f;
            V mount{.46f*r,-.165f,-.96f*r};
            V capsule{.36f*r,.16f+.011f*d.dist,-.53f*r};
            V back=capsule+V{0,.32f*cosf(tilt),-.42f*sinf(tilt)};
            if(mic.active){
                capsule=mic.position+V{0,-h*.5f,0};
            pickupLobe(*this,mic,capsule,1.23f,&mic!=d.pickup,[&](Vec3 v){return point(v,0u);});
                back=capsule+mic.axis*.45f;
            }
            tube(mount,back,.026f,.026f,chrome);
            tube(mount,mount+V{0,.12f,.105f},.073f,.073f,0x202329);
            tube(back,capsule,.077f,.098f,0x272e35,10,.27f);
            tube(capsule,capsule+(capsule-back)*.35f,.104f,.072f,(&mic!=d.pickup?0x56dfc4:d.mic==1?brass:0x737987),10,.52f);
            tube(capsule+(capsule-back)*.35f,capsule+(capsule-back)*.40f,.072f,.005f,0x202222);
        }
        if(!capture&&view.hands&&t<.26f&&d.force>0){tag=index*12;hand(d,impact,t,Reach::Conga);}
    }
    void build(const Pose& p){
        projectFrame(p);
        p.pan.apply(triangles);
    }
    void projectFrame(const Pose& p){
        triangles.clear();ids.clear();patches.clear();
        if(p.count<1 || p.count>int(std::size(p.drums)))return;
        if(p.focus && (p.selected<0 || p.selected>=p.count))return;
        ca=cosf(p.yaw);sa=sinf(p.yaw);cp=cosf(p.pitch);sp=sinf(p.pitch);
        int n=p.focus?1:p.count;
        fit=std::min(1.f,3.75f/n);
        float width=0,h=0;
        for(int i=0;i<n;i++){
            auto d=p.drums[p.focus?p.selected:i];
            width+=d.r*std::max(1.15f,d.belly)*2+.13f;
            h=std::max(h,d.h);
        }
        scale=p.zoom*std::min(556.f/width,348.f/(2.03f+.9f*h));
        float at=-width*.5f;
        for(int i=0;i<n;i++){
            int index=p.focus?p.selected:i;
            auto& d=p.drums[index];
            float half=d.r*std::max(1.15f,d.belly)+.065f;
            float across=at+half;
            offset={across,h*.48f-.20f,-std::abs(across)*.17f};
            drum(p,index);at+=2*half;
        }
    }
};
} // namespace pulso::art::congas

#endif // PULSO_ART_CONGAS_HPP
