// SPDX-License-Identifier: MIT
#pragma once
#include "hand_drum.hpp"

namespace pulso::art::shakers {
enum class Form { Maraca, Mini, Beaded, Egg, Shekere, Caxixi, Tube, DoubleTube, Cabasa };
struct Rattle {
    Form form=Form::Maraca;
    float size=1, age=10, strength=0, span=.045f;
    int gesture=0;
    unsigned finish=0xe88a35, band=0x15665c;
};
struct Pose {
    Rattle hands[2]{};
    float yaw=0,pitch=.14f,zoom=1;
    bool threeD=true,motion=true;
    void resetView() {pan={};yaw=0; pitch=.14f; zoom=1;}
    Pose() {
        hands[1].size=.93f;
        hands[1].finish=0x23ad9b;
        hands[1].band=0xb94427;
    }
    Pan pan{};
    PickupPose pickup[2]{};
};

// A point on a turned surface is shaded in camera space, then projected.
// IDs use eight regions per hand. Bodies play a push, grips a tap and
// the bead net or the base of a basket selects the return stroke.
struct Mesh : detail::HandDrumMesh {
    float leanC,leanS,twistC,twistS,centerX,centerY,lag;
    float yawC,yawS;
    int base;
    V turn(V p) const {
        V a={twistC*p.x+twistS*p.z,p.y,twistC*p.z-twistS*p.x};
        V b={leanC*a.x-leanS*a.y,leanS*a.x+leanC*a.y,a.z};
        V c={yawC*b.x+yawS*b.z,b.y,yawC*b.z-yawS*b.x};
        return {c.x,c.y*cp-c.z*sp,c.y*sp+c.z*cp};
    }
    Vertex node(V p, V n, unsigned rgb,float gloss=.14f,float grain=1) const {
        n=turn(n);
        float l=std::max(0.f,-.46f*n.x+.66f*n.y+.59f*n.z);
        float rim=std::max(0.f,.91f*n.x-.18f*n.y+.25f*n.z);
        float h=std::clamp(-.34f*n.x+.40f*n.y+.85f*n.z,0.f,1.f);
        float spot=std::pow(h,34.f)*.75f+std::pow(h,130.f);
        float value=(.45f+.64f*l+.20f*rim)*grain;
        p=turn(p);
        float k=scale/(1-.00068f*p.z);
        return {centerX+k*p.x,centerY+k*p.y,.5f-p.z*.0021f,
                color(rgb,value,gloss*(214*spot+85*rim*rim*rim))};
    }
    void ring(float y,float top,float r,float end,unsigned rgb,float gloss=.15f,
              float ox=0,int sides=48,bool wood=false) {
        float slope=std::atan2(r-end,top-y);
        auto vert=[&](int i,float h,float radius) {
            float t=i*tau/sides;
            V p=polar(radius,t,h); p.x+=ox;
            float tint=wood?1+.054f*sinf(17*t+.012f*h)+.023f*cosf(26*t-.067f*h):1;
            return node(p,polar(cosf(slope),t,sinf(slope)),rgb,gloss,tint);
        };
        for(int i=0;i<sides;++i)
            quad(vert(i,y,r),vert(i+1,y,r),vert(i+1,top,end),vert(i,top,end));
    }
    void wire(V a,V b,float r,unsigned rgb,int segments=5) {
        V dir=(b-a).unit(),u=dir.cross(std::abs(dir.y)>.9f?V{1,0,0}:V{0,1,0}).unit();
        V v=dir.cross(u);
        for(int i=0;i<segments;++i) {
            auto normal=[&](int j){float t=tau*j/segments;return u*cosf(t)+v*sinf(t);};
            V m=normal(i),n=normal(i+1);
            quad(node(a+m*r,m,rgb),node(a+n*r,n,rgb),node(b+n*r,n,rgb),node(b+m*r,m,rgb));
        }
    }
    void bead(V o,float r,unsigned rgb,bool steel=false) {
        auto point=[&](int i,int j){
            float t=tau*j/6, a=tau*(i-1.5f)/6;
            V n=polar(cosf(a),t,sinf(a));
            return node(o+n*r,n,rgb,steel?.92f:.39f);
        };
        for(int i=0;i<3;++i) for(int j=0;j<6;++j)
            quad(point(i,j),point(i,j+1),point(i+1,j+1),point(i+1,j));
    }
    void handle(float bottom,float top,unsigned finish) {
        tag=base+5;
        float span=top-bottom;
        constexpr float radii[]={.3f,7,10,10,9,8,7.4f,8.5f,11,12,12};
        constexpr float dist[]={0,.018f,.054f,.083f,.12f,.20f,.53f,.78f,.88f,.94f,1};
        for(int i=0;i<10;++i)
            ring(bottom+span*dist[i],bottom+span*dist[i+1],radii[i],radii[i+1],
                 i==3 || i==8 ? finish : i==1?0x7e3920:0xd98846,.24f,0,28,true);
        ring(bottom+span*.126f,bottom+span*.149f,9.14f,9.1f,0x592816);
        ring(bottom+span*.172f,bottom+span*.19f,8.7f,8.6f,0xffd38d);
        tag=base;
    }
    void oval(const Rattle& d) {
        bool egg=d.form==Form::Egg,net=d.form==Form::Shekere,beads=d.form==Form::Beaded||net;
        float y0=egg?0:net?-19:43;
        float height=egg?79:net?74:66;
        float width=egg?59:net?83:55;
        float shape=egg?.15f:net?.27f:.12f;
        auto radial=[&](float t){return width*cosf(t)*(1-shape*sinf(t));};
        auto vert=[&](float t,float a,unsigned rgb,float add=0.f){
            float r=radial(t), y=y0+height*sinf(t);
            float ny=width*(sinf(t)*(1-shape*sinf(t))+shape*cosf(t)*cosf(t));
            float k=(!egg && !net)?1+.036f*sinf(a*12+t*7)+.014f*cosf(t*26-a*5):1;
            return node(polar(r+add,a,y),polar(height*cosf(t),a,ny).unit(),rgb,egg?.58f:.34f,k);
        };
        auto strip=[&](float a,float b,unsigned rgb,float add=0.f){
            for(int i=0;i<56;++i) {
                float u=tau*i/56,v=tau*(i+1)/56;
                quad(vert(a,u,rgb,add),vert(a,v,rgb,add),vert(b,v,rgb,add),vert(b,u,rgb,add));
            }
        };
        if(!net&&!egg) handle(-122,-14,d.band);
        for(int j=-16;j<16;++j)
            strip(j*tau/64,(j+1)*tau/64,d.finish);
        if(!beads) {
            unsigned cream=0xffe5b1;
            strip(-.28f,.19f,0x301f23,.85f);
            strip(-.264f,.174f,cream,1.25f);
            strip(-.225f,.135f,d.band,1.65f);
            for(int j=0;j<21;++j) {
                auto v=[&](float offset,float t,unsigned rgb){return vert(t,(j+offset)*tau/21,rgb,2.45f);};
                unsigned ink=j%3==0?0xffb142:cream;
                quad(v(.03f,-.045f,ink),v(.5f,.105f,ink),v(.97f,-.045f,ink),v(.5f,-.195f,ink));
                quad(v(.31f,-.045f,d.band),v(.5f,.02f,d.band),v(.69f,-.045f,d.band),v(.5f,-.11f,d.band));
            }
            strip(-.35f,-.326f,d.band,.56f);
            strip(.24f,.269f,d.band,.56f);
            if(!egg) {
                strip(.83f,.88f,d.band,.41f);
                strip(.89f,.919f,cream,.41f);
                strip(-1.15f,-1.047f,0x682f1e,.4f);
            }
        } else {
            if(net) {
                ring(28,52,46,26,d.finish);
                ring(52,89,26,22,0xcf7533,.16,0,40,true);
                ring(82,87,23.4,23.6,d.band);
                ring(87,93,23.6,25.8,0xe6a05b);
                ring(93,93,25.8,18,0xffc776);
                ring(92,92,18,.01,0x301b13);
            }
            tag=base+1;
            int rows=net?8:7, strands=net?19:15;
            auto wp=[&](int j,int i) {
                float a=(j+.5f*(i%2))*tau/strands+.012f*lag*i;
                float t=-1.15f+2.02f*i/rows;
                return polar(radial(t)+4+fabsf(lag),a,y0+height*sinf(t)+lag*4);
            };
            for(int i=0;i<=rows;++i) for(int j=0;j<strands;++j) {
                V here=wp(j,i);
                if(i) for(int step:{0,i%2?1:-1}) wire(here,wp(j+step,i-1),.86f,0x603624,4);
                bead(here,net?4.5f:3.7f,(i+j)%3==0?0xf7db98:d.band);
            }
        }
    }
    void cylinder(const Rattle& d,float x,float r) {
        // Brushed metal shell with rolled end caps, dark gasket and two bands.
        for(int i=0;i<32;++i) {
            float a=-86+i*5.375f;
            ring(a,a+5.375f,r,r,d.finish,.85f,x,32);
        }
        for(int side:{-1,1}) {
            tag=base+5;
            float k=side*86;
            ring(k-2,k+2,r+1,r+1,0x424447,.44f,x);
            ring(k-1,k+1,r+1.3f,r+1.3f,0xf5e5c6,.8f,x);
            ring(k,k,r,.01,0x919394,.62f,x);
            tag=base;
            float h=side*68;
            ring(h-3,h+3,r+.36f,r+.36f,d.band,.3f,x);
        }
        ring(-19,19,r+.45f,r+.45f,d.band,.35f,x);
        for(int i=-1;i<=1;++i) ring(i*6-1,i*6+1,r+.8f,r+.8f,0xffdc9a,.2f,x);
    }
    void cabasa(const Rattle& d) {
        handle(-113,11,d.band);
        ring(-6,79,61,61,0x343d41,.65f);
        for(float h:{-15.f,78.f}) {
            ring(h,h+4,60,66,d.finish,.25f);
            ring(h+4,h+11,66,66,d.finish,.25f,0,48,true);
            ring(h+11,h+14,66,61,0xce894a);
            ring(h+14,h+14,61,.01f,d.finish);
            ring(h,h,61,.01f,0x733a1b);
        }
        tag=base+1;
        for(int j=0;j<8;++j) for(int i=0;i<38;++i) {
            float t=(i+.35f*(j%2))*tau/38+lag*.32f;
            bead(polar(62.6f,t,4+9.7f*j),4.7f,(i+j)%4?0xc8d1d2:0xe3e0c8,true);
        }
    }
    void woven(const Rattle& d) {
        for(int i=0;i<14;++i) {
            float r=68-i*2.94f, y=-87+i*9;
            ring(y,y+9,r,r-2.94f,0x683617);
            for(int j=0;j<30;++j) {
                float a=tau*(j+.5f*(i%2))/30;
                V v=polar(r+1,a,y+5),u=polar(r+3,a+.09f,y+4),w=polar(r+1,a+.208f,y+5);
                unsigned color=(i==2 || i==11)?d.band:((i+j)%3?d.finish:0xefbc65);
                wire(v,u,3.7f,color); wire(u,w,3.7f,color);
            }
        }
        for(int j=0;j<30;++j) wire(polar(69,tau*j/30,-87),polar(28,tau*j/30,40),2.05f,0xa96328);
        ring(39,44,30,.1f,0xb8743c);
        tag=base+1;
        ring(-94,-86,64,70,0x90431e);
        ring(-94,-94,64,.01f,0xfad781);
        tag=base+5;
        for(int i=0;i<20;++i) {
            auto p=[](int k){float t=k*tau/40;return V{28*cosf(t),40+59*sinf(t),0};};
            wire(p(i),p(i+1),6,d.finish,9);
        }
    }
    void build(const Pose& pose){
        projectFrame(pose);
        if(pose.threeD)pose.pan.apply(triangles);
    }
    void projectFrame(const Pose& pose){
        triangles.clear(); ids.clear();
        if(!pose.threeD) return;
        cp=cosf(pose.pitch); sp=sinf(pose.pitch);
        yawC=cosf(pose.yaw); yawS=sinf(pose.yaw);
        tag=-1;leanC=twistC=1;leanS=twistS=centerX=centerY=0;
        scale=pose.zoom;
        for(auto& m:pose.pickup)if(m.active){
            pickupLobe(*this,m,m.position,105.f,&m!=pose.pickup,[&](Vec3 v){return node(v,{0,1,0},0u);});
            wire(m.position,m.position+m.axis*42.f,7,0x3f494e,12);
            wire(m.position-m.axis*10.f,m.position,9,&m==pose.pickup?0xfbb168:0x56dfc4,12);
        }
        for(int h=0;h<2;++h) {
            base=tag=h*8;
            auto& d=pose.hands[h];
            float dir=h?1.f:-1.f,age=std::max(0.f,d.age);
            float phase=age/(.045f+d.span);
            float kick=(pose.motion && phase<3.f && d.gesture!=7)?d.strength*expf(-1.82f*phase):0;
            float sign=d.gesture==1?-1:1;
            float swing=sign*kick*(sinf(8*phase+.8f));
            lag=sign*kick*sinf(10*phase-.3f);
            bool longHandle=d.form==Form::Maraca || d.form==Form::Beaded || d.form==Form::Mini;
            float angle=dir*((longHandle?.61f:.22f)+.33f*swing);
            leanC=cosf(angle); leanS=sinf(angle);
            float twist=.18f+pose.yaw+(d.form==Form::Cabasa?swing*.65f:.12f*swing);
            twistC=cosf(twist); twistS=sinf(twist);
            centerX=dir*(114-11*swing)*pose.zoom; centerY=12*swing;
            scale=pose.zoom*d.size;
            switch(d.form) {
            case Form::Caxixi: woven(d);break;
            case Form::Cabasa: cabasa(d);break;
            case Form::Tube: cylinder(d,0,42); break;
            case Form::DoubleTube: for(float x:{-32.f,32.f}) cylinder(d,x,30.7f); break;
            default: oval(d);break;
            }
        }
    }
};
} // namespace pulso::art::shakers
