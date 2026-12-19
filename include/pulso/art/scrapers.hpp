// SPDX-License-Identifier: MIT
#pragma once
#include "hand_drum.hpp"

namespace pulso::art::scrapers {
enum class Form { Gourd, Slim, Steel, Resin, Fish, Spring, Cane };
// The working band runs from mouth to tail. Side is signed, positive
// toward the upper shoulder when viewed from the front.
struct Point {float along=.5f,side=0;};
inline constexpr float shoulder=1.03f;
struct Pose {
    Form form=Form::Gourd;
    float yaw=.34f,pitch=.10f,zoom=1,position=.42f,contact=0,angle=.5f;
    int ridges=22,tines=1,springs=3;
    unsigned finish=0xeaa243;
    bool threeD=true,motion=true,ribbed=false;
    bool surface=false;
    float side=0,lean=0;                 // -1 .. 1
    std::array<float,10> load{};          // 0 lifted, 1 or above firmly seated
    std::array<Point,24> path{};
    int pathSize=0;
    void resetView() {pan={};yaw=.34f; pitch=.10f; zoom=1;}
    Pan pan{};
    PickupPose pickup[2]{};
};

// The body is turned about X. The mouth is at -X, the tail at +X.
// Tag 0 is the ridged surface, 1 the rim, 2 the scraper.
struct Mesh : detail::HandDrumMesh {
    Pan pan{};
    Form form{};
    unsigned finish=0;
    float slope=0;
    bool metal=false;
    V view(V p) const {
        float x=p.x*ca+p.z*sa,z=p.z*ca-p.x*sa,y=p.y*cp-z*sp;
        return {x-y*slope,y+x*slope,z*cp+p.y*sp};
    }
    Vertex node(V p,V n,unsigned rgb,float grain=1,float gloss=.2f) const {
        p=view(p);n=view(n);
        float k=scale/(1-.00049f*p.z);
        float light=std::max(0.f,-.48f*n.x+.7f*n.y+.54f*n.z);
        float rim=std::max(0.f,.69f*n.x-.51f*n.y+.21f*n.z);
        float h=std::clamp(-.30f*n.x+.44f*n.y+.84f*n.z,0.f,1.f);
        float shine=powf(h,44)*1.6f+powf(h,178)*1.7f+.58f*rim*rim;
        float lum=.43f+.64f*light+.12f*rim;
        if(gloss>.6f) {
            float u=n.y+.22f*n.x;
            lum=.70f+.17f*sinf(u*7)+.095f*cosf(u*18)+.13f*n.y;
            shine+=.66f*expf(-145*(u+.51f)*(u+.51f));
        }
        return {pan.x+p.x*k,pan.y+(p.y-11)*k,.5f-p.z*.00146f,color(rgb,lum*grain,gloss*137*shine)};
    }
    void rod(V a,V b,float r,float end,unsigned rgb,float gloss=.24f,int sides=12) {
        V dir=(b-a).unit(),u=dir.cross(std::abs(dir.y)>.9f?V{1,0,0}:V{0,1,0}).unit();
        V v=dir.cross(u);
        auto normal=[&](int i){float t=tau*i/sides;return u*cosf(t)+v*sinf(t);};
        V m=u;
        for(int i=1;i<=sides;++i) {
            V n=normal(i);
            quad(node(a+m*r,m,rgb,1,gloss),node(a+n*r,n,rgb,1,gloss),
                 node(b+n*end,n,rgb,1,gloss),node(b+m*end,m,rgb,1,gloss));
            m=n;
        }
    }
    float radius(float x) const {
        float u=x/215.f;
        switch(form) {
        case Form::Slim: return 43-10*u-7*u*u;
        case Form::Cane: return 34-3*u;
        case Form::Fish: return 45-12*u*u-8*u;
        case Form::Steel: return 69;
        case Form::Resin: return 62-11*u*u-7*u;
        default: return 65-15*u*u-6*u+1.6f*sinf(5*u);
        }
    }
    float bend(float x) const {
        return (form==Form::Gourd || form==Form::Slim)?x*x*.00017f:0.f;
    }
    void sleeve(float a,float b,float r,float end,unsigned rgb,float grain=1,float gloss=.2f,
                int sides=40, float crown=0) {
        // Fluted front, smooth back. Taper the cut out near the side walls.
        float d=atan2f(r-end,b-a);
        auto edge=[&](int i,float x,float rad) {
            float t=tau*i/sides,y=sinf(t),z=cosf(t);
            float cut=std::clamp((z+.19f)*2.7f,0.f,1.f);
            float v=rad+crown*cut;
            float streak=metal?1.f:1+.039f*cosf(17*t+.02f*x)+.057f*sinf(9*t-.011f*x);
            return node({x,bend(x)+v*y,v*z},{sinf(d),cosf(d)*y,cosf(d)*z},rgb,grain*streak,gloss);
        };
        auto u=edge(0,a,r),v=edge(0,b,end);
        for(int i=1;i<=sides;++i) {
            auto w=edge(i,a,r),z=edge(i,b,end);
            quad(u,v,z,w);
            u=w;v=z;
        }
    }
    void banding(float x,unsigned rgb) {
        auto stripe=[&](float start,float stop,unsigned c){
            sleeve(x+start,x+stop,radius(x+start)+1,radius(x+stop)+1,c);
        };
        stripe(-17,-15,0x732e1b);stripe(-15,-12,0xffe6ae);stripe(-12,12,rgb);
        stripe(12,15,0xffe6ae);stripe(15,17,0x732e1b);
        for(int i=0;i<14;++i) {
            float t=tau*i/14;
            auto gem=[&](float dx,float dt,unsigned color,float extrude) {
                float r=radius(x+dx)+extrude,y=sinf(t+dt),z=cosf(t+dt);
                return node({x+dx,bend(x+dx)+r*y,r*z},{0,y,z},color);
            };
            auto diamond=[&](float w,float a,unsigned c,float r) {
                quad(gem(w,0,c,r),gem(0,a,c,r),gem(-w,0,c,r),gem(0,-a,c,r));
            };
            diamond(9,.18f,0xffecb4,2.3f);
            diamond(4,.079f,0xd25429,2.6f);
        }
    }
    void body(int count,bool ribbed) {
        tag=0;
        for(int k=0;k<count;++k) {
            float u=-156+312.f*k/count,w=312.f/count;
            if(metal && !ribbed) {
                // Staggered upset steel teeth.
                for(int j=0;j<40;++j) {
                    auto surface=[&](float t,float x,float r,float shade) {
                        return node({x,r*sinf(t),r*cosf(t)},{0,sinf(t),cosf(t)},finish,shade,.82f);
                    };
                    float t=(j+.5f*(k%2))*tau/40;
                    auto a=surface(t,u,69,1),b=surface(t+.075f,u+.5f*w,70.4f,1.41f);
                    auto c=surface(t+.157f,u,69,.66f),d=surface(t+.157f,u+w,69,.68f);
                    auto e=surface(t,u+w,69,1);
                    quad(a,c,b,e);quad(b,c,d,e);
                }
            } else {
                float depth=std::min(3.5f,.24f*w);
                auto ridge=[&](float a,float b,float left,float right,float l) {
                    float x=u+a*w,y=u+b*w;
                    sleeve(x,y,radius(x)+left*depth,radius(y)+right*depth,finish,l,metal?.82f:.18f,32);
                };
                ridge(0,.17f,-1,.06f,.67f);
                ridge(.17f,.37f,.06f,.29f,1.09f);
                ridge(.37f,.80f,.29f,0,1);
                ridge(.80f,1,0,-1,.84f);
            }
        }
        tag=1;
        for(float s:{-1.f,1.f}) {
            auto ring=[&](float x,float y,float r,float h,unsigned c,float shine=.24f){
                if(s<0) sleeve(-y,-x,h,r,c,1,shine);
                else sleeve(x,y,r,h,c,1,shine);
            };
            float a=radius(156*s),b=radius(215*s);
            ring(156,215,a,b,finish,metal?.87f:.29f);
            if(metal) {
                ring(207,211,69,71,0xcbd8e3,.86f);
                ring(211,215,71,70,0xcbd8e3,.86f);
                ring(152,156,69,69,0x56646d,.78f);
            } else banding(181*s,form==Form::Fish?0x198358:0x116462);
            bool mouth=metal || (form!=Form::Fish && (s<0 || form==Form::Cane));
            if(mouth) {
                ring(215,219,b,b-2,metal?0xe0e9f1:0xffca7b,.47f);
                ring(219,219.2f,b-2,b-6,metal?0xd6e3ed:0xf1b264);
                ring(216,219,b-7,b-6,metal?0x576167:0xaa5525);
                ring(190,216,b-9,b-7,metal?0x26313c:0x572815,.06f);
                ring(189,190,0,b-9,metal?0x16232d:0x331711,.01f);
            } else if(form==Form::Fish) {
                if(s<0) {
                    ring(215,244,b,19,0xe74537);
                    ring(244,252,19,4,0xd73632);ring(252,253,4,0,0x631921);
                    for(float z:{-1.f,1.f}) {
                        rod({-218,8,z*31},{-218,8,z*41},11,10,0xfff3bd);
                        rod({-218,8,z*41},{-218,8,z*43},7,0,0x101114);
                    }
                } else {
                    ring(215,235,b,14,0x168552);ring(235,263,14,30,0xde3825);
                    ring(263,265,30,0,0xb62422);
                }
            } else {
                ring(215,230,b,b*.80f,finish);ring(230,242,b*.8f,b*.43f,finish);
                ring(242,246,b*.43f,0,0x994c21);
            }
        }
        if(metal) {
            for(float s:{-1.f,1.f}) rod({s*84,-56,0},{s*84,-93,0},7,7,0xafc2ce,.9f);
            rod({-91,-93,0},{91,-93,0},7,7,0xc6d5db,.88f);
        }
    }
    void springs(int count,int coils) {
        auto plate=[&](V o,V x,V y,unsigned rgb) {
            V n=x.cross(y).unit();
            quad(node(o,n,rgb),node(o+x,n,rgb),node(o+x+y,n,rgb),node(o+y,n,rgb));
        };
        tag=1;
        plate({-208,-58,0},{416,0,0},{0,116,0},0x525f6f);
        for(float s:{-1.f,1.f}) {
            plate({-208,58*s,0},{416,0,0},{0,0,24},finish);
            plate({188*s,-58,24},{20*s,0,0},{0,116,0},finish);
            plate({208*s,-58,0},{0,0,24},{0,116,0},finish);
            rod({-208,58*s,24},{208,58*s,24},3,3,0xd4dfea,.92f);
            rod({181*s,-58,24},{181*s,58,24},7,7,0xc5d2dc,.89f);
        }
        tag=0;
        for(int j=0;j<count;++j) {
            float y=102.f*((j+.5f)/count-.5f);
            V last={-184,y,32};
            for(int i=1;i<=coils*6;++i) {
                float u=i*tau/6;
                V p={-184+368.f*i/(coils*6),y+9*sinf(u),23+9*cosf(u)};
                rod(last,p,1.56f,1.56f,finish,.93f,4);
                last=p;
            }
        }
    }
    // Exclude the moving tool and trace when dragging through them.
    std::size_t bodyEnd=0;
    static V normal(float side) {
        float t=side*shoulder;
        return {0,sinf(t),cosf(t)};
    }
    V face(Point pt,float height=0) const {
        float x=(std::clamp(pt.along,0.f,1.f)-.5f)*312;
        return V{x,bend(x),0}+normal(pt.side)*(radius(x)+height);
    }
    Vertex project(Point pt) const {
        return node(face(pt),normal(pt.side),0);
    }
    // Invert node() and view() on the three original vertices. A single
    // screen x coordinate cannot locate the rake on a rotated gourd.
    V unproject(Vertex a) const {
        float z=(.5f-a.z)/.00146f, k=(1-.00049f*z)/scale;
        float u=(a.x-pan.x)*k,v=(a.y-pan.y)*k+11;
        float x=(u+v*slope)/(1+slope*slope), y=v-x*slope;
        float w=z*cp-y*sp;
        return {x*ca-w*sa,y*cp+z*sp,x*sa+w*ca};
    }
    bool locate(std::size_t first,float u,float v,Point& out,bool clampSide=false) const {
        if(first>=bodyEnd || first%3 || articulation(first)!=0) return false;
        V a=unproject(triangles[first]),b=unproject(triangles[first+1]),c=unproject(triangles[first+2]);
        V p=a*(1-u-v)+b*u+c*v;
        float y=atan2f(p.y-bend(p.x),p.z)/shoulder;
        if(p.z<=0 || (!clampSide && std::abs(y)>1.02f)) return false;
        out={std::clamp(.5f+p.x/312,0.f,1.f),std::clamp(y,-1.f,1.f)};
        return true;
    }
    void trace(const Pose& d) {
        tag=2;
        for(int i=1;i<std::clamp(d.pathSize,0,int(d.path.size()));++i) {
            V a=face(d.path[i-1],2.2f),b=face(d.path[i],2.2f);
            float width=.65f+1.15f*i/d.pathSize;
            rod(a,b,width,width,0x63ffda,.12f,6);
        }
    }
    void tool(const Pose& d) {
        tag=2;
        float u=d.motion?std::clamp(d.position,0.f,1.f):.42f;
        float force=d.motion?std::clamp(d.contact,0.f,1.f):0;
        float x=(u-.5f)*312,z=form==Form::Spring?32:radius(x);
        int count=std::clamp(d.tines,1,10);
        V start={x,bend(x),z+1+14*std::max(0.f,1-6*force)};
        V dir=V{.86f-.5f*d.angle,.61f,.30f+.48f*d.angle}.unit();
        bool playing=d.surface && d.motion;
        float side=playing?std::clamp(d.side,-1.f,1.f):0;
        V n=normal(side), across={0,n.z,-n.y};
        float hover=14*std::max(0.f,1-6*force);
        if(playing) {
            start=face({u,side},1.6f+hover);
            dir=(V{dir.x,0,0}+across*dir.y+n*dir.z).unit();
        }
        auto shaft=[&](float a,float b,float r,float h,unsigned c,float shine=.26f) {
            rod(start+dir*a,start+dir*b,r,h,c,shine,16);
        };
        if(count==1) {
            if(playing && force>0) rod(start,start+dir*3,3.7f,3.7f,0x60ffd1);
            shaft(0,5,.1f,4,0xb97035);shaft(5,79,4,6,0xffce89);
        } else {
            for(int j=0;j<count;++j) {
                float y=(j/(count-1.f)-.5f)*53;
                V a=start+V{0,y,-y*y*.005f},b=start+dir*65+V{0,y*.31f,0};
                unsigned tint=0xd1deeb;
                if(playing) {
                    float t=2.f*j/(count-1)-1;
                    float roll=std::clamp(d.lean,-1.f,1.f);
                    float w=std::clamp(d.load[j],0.f,1.f);
                    float lift=std::max(0.f,std::abs(roll)-t*roll-1.15f)*17;
                    a=face({u,side+.36f*t},1.65f+hover+lift);
                    b=start+dir*65+across*(9*t)-n*(roll*t*10);
                    tint=w>0?0xd1deeb:0x6a7479;
                    if(force>0 && w>0) {
                        float r=1.4f+1.55f*w;
                        rod(a,a+(b-a)*.08f,r,r,0x60ffd1,.14f,8);
                    }
                }
                rod(a,b,1.23f,1.38f,tint,.94f,6);
                rod(b,start+dir*79,1.38f,1.38f,0xc7d7e0,.94f,6);
            }
        }
        shaft(74,89,7,10,0xb6c9d7,.85f);
        shaft(89,96,11,13,0xfbd091);shaft(96,155,13,11,0x9b4328);
        shaft(104,110,13.2f,13.2f,0xffcb7d);shaft(142,146,12,12,0xffcb7d);
        shaft(155,161,11,8,0xe8a35b);shaft(161,162,8,0,0x753423);
    }
    void build(const Pose& d) {
        triangles.clear();ids.clear();bodyEnd=0;
        if(!d.threeD) return;
        pan=d.pan;form=d.form;finish=d.finish;metal=form==Form::Steel;
        ca=cosf(d.yaw);sa=sinf(d.yaw);cp=cosf(d.pitch);sp=sinf(d.pitch);
        scale=d.zoom*(metal?.91f:1);slope=-.073f;
        int n=std::clamp(d.ridges,4,128);
        if(form==Form::Spring) springs(std::clamp(d.springs,2,5),n);
        else body(n,d.ribbed);
        bodyEnd=triangles.size();
        if(d.surface && d.motion) trace(d);
        tool(d);
        tag=-1;
        for(auto& m:d.pickup)if(m.active){
            pickupLobe(*this,m,m.position,105.f,&m!=d.pickup,[&](Vec3 v){return node(v,{0,1,0},0u);});
            rod(m.position+m.axis*44.f,m.position,6,9,0x303941);
            rod(m.position,m.position-m.axis*11.f,10,8,&m==d.pickup?0xfbb168:0x56dfc4);
        }
    }
};
} // namespace pulso::art::scrapers
