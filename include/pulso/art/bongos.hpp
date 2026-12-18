// SPDX-License-Identifier: MIT
#ifndef PULSO_ART_BONGOS_HPP
#define PULSO_ART_BONGOS_HPP
#include "hand_drum.hpp"

namespace pulso::art::bongos {
struct Instrument {
    float r=1,h=5,belly=1.15,force=0,time=10,pos=.6,tilt=.25,dist=20,axis=20;
    float hz=249,decay=.62,pressure=0,cup=.45,span=.5;
    unsigned rgb=0xdf8836;
    int lugs=4,art=0,wood=0,skin=0,mic=0;
    bool left=false;
};
struct Pose {
    Instrument drums[3];
    bool lefty=false;
    int count=3,selected=0,mode=0;
    float yaw=-.08f,pitch=.575f,zoom=1;
    bool vibrate=true,focus=false,hands=true,mics=true;
    void resetView(){yaw=-.08f;pitch=.575f;zoom=1;}
};

struct Mesh : detail::HandDrumMesh {
    void block(V center,V half,unsigned rgb){
        auto face=[&](V p,V u,V v,float light){
            unsigned shade=color(rgb,light);
            quad(point(p-u-v,shade),point(p+u-v,shade),point(p+u+v,shade),point(p-u+v,shade));
        };
        V x{half.x,0,0},y{0,half.y,0},z{0,0,half.z};
        for(float side:{-1.f,1.f}){
            face(center+x*side,y,z,.68);face(center+y*side,x,z,side>0?1.2f:.4f);
            face(center+z*side,x,y,.88);
        }
    }
    void mic(const Instrument& d,int index,V foot,V aim){
        tag=100+index;
        float tilt=d.axis*.0174533f;
        V head=aim+V{0,.12f+.013f*d.dist,-.006f*d.dist};
        V top=head+V{0,.46f*cosf(tilt),-.46f*sinf(tilt)};
        V axis=top-head;
        tube(foot,top,.024f,.025f,0xc3c6c8);
        tube(foot,foot+V{0,.13f,0},.08f,.075f,0x1a252a);
        tube(top,head,.069f,.09f,0x242933,12,.16f);
        tube(head,head-axis*.35f,.10f,.095f,d.mic==1?0xd3a668:0x8a939b,16,.42f);
        tube(head-axis*.35f,head-axis*.42f,.095f,.003f,0x202427);
        tube(top,top+axis*.06f,.07f,.004f,0x111820);
        tube(top-axis*.6f,top-axis*.64f,.089f,.089f,0x57b3dc,12,.2f);
    }
    void drum(const Pose& view,int index){
        auto& d=view.drums[index];
        bool chosen=index==view.selected;
        constexpr int n=64;
        unsigned chrome=0xb9ced8,brass=0xe2ac65;
        unsigned body=view.mode==2?0x226575:d.rgb;
        float r=d.r,h=d.h;
        float t=d.time*(view.mode==3?.34f:1);
        float age=std::max(0.f,t-.026f);
        float damping=5.2f/std::max(.20f,d.decay)+d.pressure*17;
        if(d.art==3||d.art==5||d.art==12)damping+=19;
        float strike=t<.026f||d.art==9?0:d.force*expf(-age*damping);
        float travel=age*std::clamp(5.4f*sqrtf(d.hz/530),2.5f,9.f);
        tag=index*12+8;
        // Stave shell with a slight waist, rolled bearing edge, two hoops
        // and full-height tension hooks. The lower end is open.
        float foot=r*std::clamp(1.89f-d.belly,.6f,1.075f);
        auto radius=[&](float u){
            return foot+(r-foot)*u+.042f*r*sinf(3.14159f*u);
        };
        for(int i=0;i<n;i++){
            float a=tau*i/n,b=tau*(i+1)/n;
            float grain=d.wood==2||d.wood==4?1.f:1.f+.105f*sinf((i/4)*5.71f)+.018f*cosf(i*6.f);
            auto wall=[&](float angle,int j){
                float u=j/10.f;
                float strip=grain*(.85f+.16f*u)*(.33f+light(angle));
                return point(polar(radius(u),angle,(u-1)*h),color(body,strip,
                    (.45f+u*.45f)*(47*shine(angle)+18*shine(angle-1.6f))));
            };
            for(int j=0;j<10;j++)quad(wall(a,j),wall(b,j),wall(b,j+1),wall(a,j+1));
            auto inner=[&](float k,float u){return point(polar(radius(u)-.07f,k,(u-1)*h),color(body,.28));};
            quad(inner(a,0),inner(b,0),inner(b,1),inner(a,1));
        }
        for(float u:{.15f,.76f}){
            float y=(u-1)*h;
            band(y,y+.024f,radius(u)+.012f,radius(u)+.012f,0x321f19,.08,n);
            band(y+.03f,y+.044f,radius(u)+.014f,radius(u)+.014f,brass,.1,n);
        }
        band(-h-.04f,-h,foot-.067f,foot+.095f,chrome,.79,n);
        band(-h,-h+.135f,foot+.095f,foot+.095f,chrome,.98,n);
        band(-h+.135f,-h+.15f,foot+.095f,foot,chrome,1.21,n);
        band(-.207f,-.111f,r+.057f,r+.071f,chrome,1,n);
        band(-.111f,-.036f,r+.071f,r+.031f,chrome,1.35f,n);
        band(-.036f,-.004f,r+.031f,r-.019f,chosen?0xfbbd71:0xbecdd1,.52f,n);
        band(-.013f,.009f,r-.005f,r,0xe6be8a,.55f,n);
        for(int j=0;j<d.lugs;j++){
            float theta=tau*(j+.5f)/d.lugs;
            V a=polar(r+.125f,theta,-.135f),b=polar(foot+.139f,theta,-h+.075f);
            tube(a,b,.027f,.029f,chrome);
            tube(polar(r,theta,-.128f),a,.077f,.065f,chrome);
            tube(a,a+V{0,-.25f,0},.05f,.041f,chrome);
            tube(b,polar(foot-.068f,theta,-h+.075f),.085f,.12f,0x8d9fba);
            tube(b,b+V{0,-.15f,0},.068f,.071f,chrome,6);
            tube(b+V{0,-.15f,0},b+V{0,-.182f,0},.071f,.001f,brass,6);
            tube(b,b+V{0,.21f,0},.074f,.045f,chrome,8);
        }
        // Maker's plate with two studs and a pair of contrasting inlays.
        float z=radius(.53f)+.019f;
        block({0,-h*.47f,z},{.185f,.103f,.02f},0xb3884a);
        block({0,-h*.47f,z+.027f},{.163f,.081f,.009f},0x282529);
        for(float side:{-1.f,1.f}){
            block({side*.036f,-h*.465f,z+.042f},{.015f,.043f+.009f*side,.008f},0xf3be71);
            tube({side*.133f,-h*.47f,z+.03f},{side*.133f,-h*.47f,z+.05f},.017f,.01f,brass);
        }
        // Thin tensioned head, hit-dependent travel and damped radial motion.
        float dx=d.pos*(d.left?-.45f:.45f),dz=d.pos*.89f;
        int rings=strike>.004f?21:14;
        auto head=[&](int j,int i){
            float u=float(j)/rings,angle=tau*i/n;
            float x=u*cosf(angle),z=u*sinf(angle),dist=std::hypot(x-dx,z-dz);
            float wave=std::sin(19*dist-travel*16)*expf(-5*fabsf(dist-travel));
            float ripple=view.vibrate?strike*(1-u*u)*(.23f*wave+.05f*sinf(33*t)*cosf(5*u)):0;
            float texture=.019f*sinf(31*x+55*z+3*cosf(8*x))+.014f*sinf(51*x-39*z)
                +.02f*sinf(9*x+3*z)*cosf(11*z)-.047f*expf(-6*(x*x+z*z));
            float shade=1.f-u*u*.17f-.06f*x+texture;
            float glow=strike*std::max(0.f,1-7*dist);
            unsigned base=d.skin==2?0xece7d9:d.skin==1?0xc79260:0xf2ce96;
            if(view.mode==2){base=0x4ecac8;shade=.46f+.3f*std::cos(7*u)+.33f*glow;}
            if(view.mode==1&&dist<.18f&&chosen)base=0xf78c36;
            return point({x*r,.009f+ripple,z*r},color(base,shade,95*glow+wave*strike*68));
        };
        std::array<Vertex,n+1> prev{},row{};
        for(int j=0;j<=rings;j++){
            tag=index*12+(j<=rings*.38?4:j>=rings*.91?8:0);
            for(int i=0;i<=n;i++){
                row[i]=head(j,i);
                if(j&&i)quad(prev[i-1],prev[i],row[i],row[i-1]);
            }
            prev=row;
        }
        tag=index*12;
        V impact{r*dx,.036f,r*dz};
        if(strike>.025f||chosen){
            float rad=(.12f+.07f*d.span+.47f*strike)*r;
            impact.y+=.082f*strike;
            for(int j=0;j<24;j++){
                auto dot=[&](int k,float radius){return point(impact+polar(radius,tau*k/24,0),
                    color(strike>.025f?0xfff4ba:0x7d4725,1));};
                quad(dot(j,rad),dot(j+1,rad),dot(j+1,rad+.042f),dot(j,rad+.042f));
            }
        }
        if(view.mics)mic(d,index,polar(r+.04f,-1.23f,-.15f),{.26f*r,.04f,-.45f*r});
        if(view.hands&&t<.26f&&d.force>0){tag=index*12;hand(d,impact,t,Reach::Bongo);}
    }
    void bell(const Pose& view){
        auto& d=view.drums[2];
        float t=d.time*(view.mode==3?.34f:1);
        float age=std::max(0.f,t-.022f);
        float hit=t<.022f||d.art==9?0:d.force*expf(-age*(4.8f/std::max(.13f,d.decay)+d.pressure*14));
        float len=d.h,wide=d.r*.78f;
        auto center=[&](float u){return V{0,.56f-.87f*u,(u-.5f)*len};};
        auto depth=[&](float u){return wide*(.27f+.32f*u);};
        auto wall=[&](float u,float a,float inner){
            float x=cosf(a),y=sinf(a);
            auto rect=[](float v){return std::copysign(powf(std::abs(v),.42f),v);};
            float w=wide*(.46f+.54f*powf(u,d.belly));
            float oscillation=view.vibrate?.038f*hit*u*u*sinf(35*age)*cosf(2*a):0;
            return center(u)+V{(w-inner+oscillation)*rect(x),(depth(u)-inner+oscillation)*rect(y),0};
        };
        constexpr int count=48;
        unsigned body=view.mode==2?0x2c7485:d.rgb;
        for(int j=0;j<16;j++){
            float u=j/16.f,v=(j+1)/16.f;
            tag=24+(j<5?4:j<12?3:j==15?8:0);
            for(int k=0;k<count;k++){
                float a=tau*k/count,b=tau*(k+1)/count;
                for(float inside:{0.f,.041f}){
                    auto node=[&](float pos,float ang){
                        float shade=inside?.048f+.24f*pos*pos*pos:.70f+.19f*sinf(ang)+.22f*cosf(ang);
                        if(!inside){
                            shade+=.12f*cosf(6*ang+.36f*pos)-.13f*cosf(10*ang);
                            shade+=.035f*sinf(65*pos+24*ang);
                            if(j==1||j==14)shade*=.79f;
                        }
                        float shine=inside?0:63*powf(std::abs(cosf(ang-.55f)),14);
                        return point(wall(pos,ang,inside),color(body,shade,shine+18*hit));
                    };
                    quad(node(u,a),node(u,b),node(v,b),node(v,a));
                }
                if(j==15){
                    auto edge=[&](float theta,float inner){return point(wall(1,theta,inner),color(0xe7ca92,.95f));};
                    quad(edge(a,0),edge(b,0),edge(b,.041f),edge(a,.041f));
                }
                if(j==0)quad(point(wall(0,a,0),color(body,.4f)),point(wall(0,b,0),color(body,.5f)),
                            point(center(0),color(body,.2f)),point(center(0),color(body,.2f)));
            }
        }
        // A soldered seam down each side and a rolled metal lip.
        for(int side:{-1,1}){
            float angle=side>0?0:tau*.5f;
            for(int j=0;j<8;j++)
                tube(wall(j/8.f,angle,0),wall((j+1)/8.f,angle,0),.015f,.015f,0x6d4b38,6,.55f);
        }
        tag=32;
        for(int j=0;j<count;j++)
            tube(wall(1,tau*j/count,0),wall(1,tau*(j+1)/count,0),.019f,.019f,0xb5935e,6,.45f);
        tag=28;
        for(int j=0;j<20;j++){
            auto loop=[&](int i){float a=tau*i/20;return center(0)+V{.18f*cosf(a),.12f,-.10f+.17f*sinf(a)};};
            tube(loop(j),loop(j+1),.033f,.033f,body,8,.5f);
        }
        V contact=center(d.pos)+V{0,depth(d.pos)+.034f,0};
        tag=24;
        if(hit>.02f||view.selected==2){
            for(int j=0;j<24;j++){
                auto ring=[&](int n,float r){
                    V v=polar(r,tau*n/24,0);v.y=-v.z*.31f;
                    return point(contact+v,color(hit>.02f?0xffd399:0x443323,1));};
                float radius=.095f+.26f*hit;
                quad(ring(j,radius),ring(j+1,radius),ring(j+1,radius+.028f),ring(j,radius+.028f));
            }
        }
        if(view.hands&&t<.32f&&d.force>0&&d.art!=9){
            float lift=std::min(1.f,std::abs(t-.022f)*7);
            V tip=contact+V{0,.072f+.7f*lift,0},dir{d.left?-.5f:.5f,.37f+.33f*d.tilt,.81f};
            tube(tip,tip+dir*1.7f,.055f,.082f,0xb77842);
            tube(tip+dir*1.45f,tip+dir*1.85f,.084f,.084f,0x4b2b23);
            tube(tip-dir*.071f,tip+dir*.09f,.028f,.071f,0xf6bf73);
        }
        if(view.mics)mic(d,2,{wide*.52f,.21f,-.60f},{wide*.55f,.58f,-.15f});
    }
    void build(const Pose& p){
        triangles.clear();ids.clear();
        if(p.focus && (p.selected<0 || p.selected>=int(std::size(p.drums))))return;
        ca=cosf(p.yaw);sa=sinf(p.yaw);cp=cosf(p.pitch);sp=sinf(p.pitch);fit=1;
        offset={0,0,0};
        float height=std::max(p.drums[0].h,p.drums[1].h);
        float width=0;
        for(int j=0;j<3;j++)width+=2*p.drums[j].r+(j==2?.42f:.45f);
        if(p.focus){
            int i=p.selected;auto& d=p.drums[i];
            scale=p.zoom*std::min(216.f/(d.r+.39f),334.f/(1.34f+d.h));
            offset={0,i==2?0.f:d.h*.37f,0};
            if(i==2)bell(p);else drum(p,i);
            return;
        }
        scale=p.zoom*std::min(535.f/width,303.f/(height+1.37f));
        float at=-width*.5f;
        float center[3];
        for(int i=0;i<3;i++){
            int d=i==2?2:p.lefty?1-i:i;
            center[d]=at+p.drums[d].r+.215f;
            at+=2*p.drums[d].r+.45f;
        }
        float level=height*.34f;
        int l=p.lefty?1:0;
        float bridge=(center[l]+p.drums[l].r+center[1-l]-p.drums[1-l].r)*.5f;
        offset={bridge,level-std::min(p.drums[0].h,p.drums[1].h)*.44f,0};
        tag=0;
        block({0,0,0},{.57f,.19f,.235f},0x683e26);
        block({0,.16f,0},{.53f,.053f,.235f},0x936035);
        for(float dir:{-1.f,1.f})
            tube({dir*.112f,.207f,0},{dir*.112f,.231f,0},.048f,.045f,0xb4c7d1,6);
        for(int i=0;i<2;i++){offset={center[i],level,0};drum(p,i);}
        offset={center[2]+.055f,-.15f,.05f};
        bell(p);
    }
};
} // namespace pulso::art::bongos

#endif // PULSO_ART_BONGOS_HPP
