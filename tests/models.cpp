// SPDX-License-Identifier: MIT
#include <pulso/art.hpp>
#include <cassert>
#include <cstdio>
#include <set>

using namespace pulso::art;

template<class Mesh, class Pose>
std::set<int> regions(Mesh& mesh, const Pose& pose, bool patterns=false) {
    mesh.build(pose);
    const auto& vertices = mesh.triangles;
    assert(!vertices.empty() && vertices.size() % 3 == 0);
    if constexpr (requires { mesh.ids; }) assert(mesh.ids.size() == vertices.size()/3);
    for (const Vertex& v : vertices) {
        assert(std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z));
        assert((v.color >> 24) == 255 || (patterns && (v.color >> 24) == 48));
    }
    std::set<int> ids;
    for (std::size_t i = 0; i < vertices.size(); i += 3)
        ids.insert(mesh.articulation(i));
    return ids;
}

template<class Mesh, class Pose>
void rack() {
    Mesh mesh;
    Pose single;
    auto tags = regions(mesh, single);
    assert(tags.contains(0) && tags.contains(2) && tags.contains(100));
    swing(single, .054f, .86f, false, false);
    assert(single.hit > 0 && single.wavePower > 0);
    swing(single, .054f, .86f, false, true);
    assert(single.hit == 0 && single.wavePower == 0);

    Pose parts[13], camera;
    camera.group = parts;
    camera.count = 13;
    for (int i = 0; i < camera.count; ++i) {
        parts[i].body = i%2;
        if constexpr (requires { parts[i].kind; }) parts[i].kind = i%6;
        swing(parts[i], .06f, .92f, true, false);
    }
    tags = regions(mesh, camera);
    for (int i = 0; i < camera.count; ++i) {
        assert(tags.contains(100+i));
        assert(tags.contains(5*i+2));
    }
    camera.count = 14;
    mesh.build(camera);
    assert(mesh.triangles.empty());
}

template<class Mesh, class Pose>
void drums() {
    Mesh mesh;
    Pose camera;
    camera.count = int(std::size(camera.drums));
    for (auto& drum : camera.drums) {
        drum.force = .91f;
        drum.time = .045f;
    }
    auto tags = regions(mesh, camera);
    for (int i = 0; i < camera.count; ++i) {
        assert(tags.contains(i*12) && tags.contains(100+i));
    }
    const auto complete = mesh.triangles.size();
    camera.hands = false;
    regions(mesh, camera);
    assert(mesh.triangles.size() < complete);
    camera.mics = false;
    camera.focus = true;
    for (int i = 0; i < camera.count; ++i) {
        camera.selected = i;
        tags = regions(mesh, camera);
        assert(tags.contains(i*12) && !tags.contains(100+i));
    }
    camera.selected=0;
    camera.drums[0].time=10;
    mesh.build(camera);
    const auto idle=mesh.triangles.size();
    camera.idleTarget=false;
    mesh.build(camera);
    assert(mesh.triangles.size()<idle);
    mesh.capture=true;
    mesh.build(camera);
    std::set<int> charts;
    for(const auto& p:mesh.patches){
        for(unsigned tri:{0,3}){
            detail::ContactPoint point;
            assert(mesh.locate(p.first+tri,.25f,.5f,point)==0);
            auto sample=mesh.sample(p,p.first+tri,.25f,.5f);
            assert(sample.area==point.area&&sample.x==point.x&&sample.y==point.y);
            assert(point.area==p.area&&std::abs(point.x)<=1.0001f&&std::abs(point.y)<=1.0001f);
            charts.insert(point.area);
        }
    }
    assert(charts==std::set<int>({1,2,3}));
    if(camera.count==3){
        camera.selected=2;
        mesh.build(camera);
        charts.clear();
        for(const auto& p:mesh.patches){
            detail::ContactPoint point;
            assert(mesh.locate(p.first,.25f,.5f,point)==2);
            assert(point.area==p.area&&point.x>=0&&point.x<=1&&point.y>=0&&point.y<=1);
            charts.insert(point.area);
        }
        assert(charts==std::set<int>({1,2,3}));
    }
    camera.selected = camera.count;
    mesh.build(camera);
    assert(mesh.triangles.empty() && mesh.ids.empty());
}

template<class Mesh,class Pose>
void checkPan(){
    Mesh m;
    Pose p;
    m.build(p);
    auto v=m.triangles;
    assert(!v.empty());
    p.pan={23,-11};
    m.build(p);
    assert(m.triangles.size()==v.size());
    for(std::size_t j=0;j<v.size();++j){
        auto t=m.triangles[j];
        assert(std::abs(t.x-v[j].x-23)<.001f&&std::abs(t.y-v[j].y+11)<.001f&&t.z==v[j].z);
    }
    p.resetView();
    assert(!p.pan.x&&!p.pan.y);
}
template<class Mesh,class Pose>
void checkMics(float offset){
    Mesh mesh;Pose p;
    auto& pair=[](Pose& camera)->auto&{
        if constexpr(requires{camera.pickup;})return camera.pickup;
        else return camera.drums[0].pickup;
    }(p);
    regions(mesh,p);
    auto initial=mesh.triangles.size();
    pair[0]={true,{0,offset,0},{0,1,0},{1,0,0},1};
    pair[1]={true,{0,0,offset},{0,0,1},{1,0,0},2};
    regions(mesh,p);
    assert(mesh.triangles.size()>initial);
    const auto plain=mesh.triangles.size();
    for(int pattern=1;pattern<=4;++pattern){
        pair[0].pattern=pattern;pair[1].pattern=5-pattern;
        regions(mesh,p,true);
        assert(mesh.triangles.size()>plain);
        auto overlays=std::count_if(mesh.triangles.begin(),mesh.triangles.end(),
                                   [](auto& v){return (v.color>>24)==48;});
        assert(size_t(overlays)==mesh.triangles.size()-plain);
    }
}

int main() {
    checkMics<cowbells::Mesh,cowbells::Pose>(1);
    checkMics<blocks::Mesh,blocks::Pose>(1);
    checkMics<congas::Mesh,congas::Pose>(2);
    checkMics<bongos::Mesh,bongos::Pose>(2);
    checkMics<timbales::Mesh,timbales::Pose>(1);
    checkMics<shakers::Mesh,shakers::Pose>(90);
    checkMics<scrapers::Mesh,scrapers::Pose>(90);
    checkPan<congas::Mesh,congas::Pose>();
    checkPan<bongos::Mesh,bongos::Pose>();
    checkPan<cowbells::Mesh,cowbells::Pose>();
    checkPan<blocks::Mesh,blocks::Pose>();
    checkPan<timbales::Mesh,timbales::Pose>();
    checkPan<shakers::Mesh,shakers::Pose>();
    checkPan<scrapers::Mesh,scrapers::Pose>();

    rack<cowbells::Mesh, cowbells::Pose>();
    rack<blocks::Mesh, blocks::Pose>();
    {
        blocks::Mesh mesh;
        blocks::Pose p,slots[6];
        for(int i=0;i<6;i++)slots[i].kind=i;
        p.group=slots;p.count=6;
        mesh.capture=true;
        mesh.build(p);
        std::set<int> seen;
        blocks::Target t;
        for(auto& patch:mesh.patches)for(int i:{0,3}){
            int part=mesh.locate(patch.first+i,.25f,.50f,t);
            auto sample=mesh.sample(patch,patch.first+i,.25f,.50f);
            assert(sample.x==t.x&&sample.y==t.y);
            assert(part==patch.part&&t.enabled&&t.x>=0&&t.x<=1&&t.y>=0&&t.y<=1);
            seen.insert(part);
        }
        assert(seen.size()==6);
        for(auto& slot:slots){
            slot.preview={true,.2f,.7f};slot.impact={true,.77f,.95f};
            mesh.build(slot);
            assert(!mesh.patches.empty()&&mesh.locate(0,0,0,t)==-1);
            assert(mesh.locate(mesh.micBegin,0,0,t)==-1);
            if(slot.kind<=1){
                auto a=mesh.site({true,.2f,0}),b=mesh.site({true,.2f,1});
                assert(std::abs(a.center.z-b.center.z)<.00001f);
                assert(a.normal.y<-.99f&&mesh.site({true,.2f,.5f}).normal.y>.99f);
            }
            mesh.capture=false;
            regions(mesh,slot);
            assert(mesh.patches.empty());
            mesh.capture=true;
        }
    }
    drums<congas::Mesh, congas::Pose>();
    drums<bongos::Mesh, bongos::Pose>();
    scrapers::Mesh guiro;
    scrapers::Pose comb;
    for(int i=0;i<=int(scrapers::Form::Cane);++i) {
        comb.form=scrapers::Form(i);
        comb.tines=i+1;
        comb.position=.1f;
        auto tags=regions(guiro,comb);
        assert(tags.contains(0) && tags.contains(1) && tags.contains(2));
        auto x=guiro.triangles.back().x;
        comb.position=.9f;
        regions(guiro,comb);
        assert(x!=guiro.triangles.back().x);
    }
    for(auto form:{scrapers::Form::Gourd,scrapers::Form::Slim}) {
        scrapers::Pose p;
        p.form=form; p.surface=true; p.tines=5; p.contact=1; p.side=.5f;
        p.pathSize=2; p.path[0]={.1f,-.7f}; p.path[1]={.7f,.5f};
        p.load={0,0,.5f,1,1}; p.lean=1;
        for(float yaw:{-.8f,.34f,1.9f}) {
            p.yaw=yaw;
            regions(guiro,p);
            assert(guiro.bodyEnd>0 && guiro.bodyEnd<guiro.triangles.size());
            for(float x:{0.f,.2f,.75f,1.f}) for(float y:{-1.f,0.f,.55f,1.f}) {
                auto a=guiro.face({x,y}),b=guiro.unproject(guiro.project({x,y}));
                assert(std::abs(a.x-b.x)+std::abs(a.y-b.y)+std::abs(a.z-b.z)<.001f);
            }
            scrapers::Point hit;
            assert(!guiro.locate(guiro.bodyEnd,0,0,hit));
            bool front=false,back=false,rim=false;
            for(std::size_t i=0;i<guiro.bodyEnd;i+=3) {
                bool ok=guiro.locate(i,.2f,.3f,hit);
                if(guiro.articulation(i)==1) {assert(!ok);rim=true;}
                else if(!ok) back=true;
                else {front=true;assert(hit.along>=0 && hit.along<=1 && std::abs(hit.side)<=1);}
            }
            assert(front && back && rim);
        }
    }
    comb.form=scrapers::Form::Steel;
    comb.ribbed=true;
    regions(guiro,comb);
    comb.threeD=false;
    guiro.build(comb);
    assert(guiro.ids.empty() && guiro.triangles.empty());
    shakers::Mesh hand;
    shakers::Pose pose;
    for(int i=0;i<=int(shakers::Form::Cabasa);++i) {
        pose.hands[0].form=pose.hands[1].form=shakers::Form(i);
        auto hits=regions(hand,pose);
        assert(hits.contains(0) && hits.contains(8));
        auto x=hand.triangles.front().x;
        pose.hands[0].age=.035f;
        pose.hands[0].strength=.8f;
        regions(hand,pose);
        assert(x!=hand.triangles.front().x);
        pose.motion=false;
        regions(hand,pose);
        assert(x==hand.triangles.front().x);
        pose.motion=true;
        pose.hands[0].age=10;
    }
    pose.threeD=false;
    hand.build(pose);
    assert(hand.triangles.empty() && hand.ids.empty());
    timbales::Mesh pair;
    const auto ids = regions(pair, timbales::Pose{});
    for (int d : {0, 8}) for (int i=0; i<6; ++i) assert(ids.contains(d+i));
    timbales::Pose player;
    player.hits[0]={.041f,.87f,.5f,.8f,0};
    player.hits[1]={.09f,1,.95f,.5f,4};
    regions(pair,player);
    const auto count=pair.triangles.size();
    player.sticks=false;
    player.vibrate=false;
    player.yaw=1.36f;
    regions(pair,player);
    assert(pair.triangles.size()<count);
    pair.capture=true;
    pair.build(player);
    std::set<int> areas;
    for(auto& patch:pair.patches){
        detail::ContactPoint point;
        int part=pair.locate(patch.first,.25f,.5f,point);
        assert(part==patch.part&&point.area==patch.area);
        assert(std::abs(point.x)<=1.00001f&&std::abs(point.y)<=1.00001f);
        areas.insert(part*3+point.area);
    }
    assert(areas==std::set<int>({1,2,3,4,5,6}));
    player.threeD=false;
    assert(regions(pair,player).contains(13));
    std::puts("All seven families passed geometry and hit-region checks.");
}
