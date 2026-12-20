// Engine-independent verification of the actual transforms used for UE instancing.
// Run from the project directory after compiling with C++20.
#include "../Source/YunQue/Logic/YQLayout.h"
#include "../Source/YunQue/Logic/YQWalk.h"
#include "../Source/YunQue/Logic/YQEncounter.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdio>
#include <iterator>
#include <iomanip>
#include <limits>
#include <cstdlib>
#include <string>
#include <set>
using namespace YQ;
namespace
{
using Store=std::array<std::vector<Instance>,SectionCount>;
int failures=0;
unsigned long long checks=0;
void Expect(bool ok,const char* note)
{
    ++checks;
    if(!ok && ++failures<=8)std::fprintf(stderr,"FAIL %s\n",note);
}
auto& Components(Store& map,Section part){return map[static_cast<int>(part)];}
Store World()
{
    Store map;
    Promenade::Build([&](Instance a)
    {
        Expect(a.origin.finite()&&std::isfinite(a.yaw),"finite transform");
        Expect(a.scale.x>0. && a.scale.y>0. && a.scale.z>0.,"positive scale");
        Components(map,a.section).push_back(a);
    });
    return map;
}
void Export(Store& map,std::ostream& out)
{
    out<<std::setprecision(14);
    out<<"part,mesh,x,y,z,yaw,sx,sy,sz,blocking\n";
    for(int i=0;i<SectionCount;++i)for(const auto& a:map[i])
        out<<ComponentName[i]<<','<<StaticAsset[i]<<','<<a.origin.x<<','<<a.origin.y<<','<<a.origin.z
           <<','<<a.yaw<<','<<a.scale.x<<','<<a.scale.y<<','<<a.scale.z<<','<<CollisionOnly(a.section)<<'\n';
}
void Geometry(Store& map)
{
    std::set<std::string> names;
    std::size_t art=0,physics=0;
    for(int i=0;i<SectionCount;++i)
    {
        names.emplace(ComponentName[i]); Expect(!map[i].empty(),"empty instance group");
        if (CollisionOnly(static_cast<Section>(i))) physics+=map[i].size();
        else art+=map[i].size();
    }
    Expect(names.size()==SectionCount,"name collision");
    Expect(Components(map,Section::Tower).size()==36,"there must be 36 towers");
    Expect(Components(map,Section::Rail).size()==2952,"rail count");
    Expect(Components(map,Section::Plinth).size()==290,"both column rows must include both ends");
    const auto& disks=Components(map,Section::Disk);
    const auto& stars=Components(map,Section::Pointer);
    Expect(stars.size()==36 && disks.size()==36,"one index per bay");
    Expect(Components(map,Section::Light).size()==4,"both pairs of end lights");
    Expect(Components(map,Section::Gable).size()==2,"closed roof");
    for(std::size_t j=0;j<stars.size() && j<disks.size();++j)
    {
        const double s=Promenade::BellAt(static_cast<int>(j));
        Expect((stars[j].origin-disks[j].origin).len()<1.e-6,"miscentred pointer");
        Expect(std::abs(Wrap(stars[j].yaw-Hall::Facing(s)-Turn*j/Hall::Bays))<1.e-8,"pointer angle");
        for(int k=0;k<120;++k)
            Expect(Hall::Contains(disks[j].origin+X.yaw(Turn*k/120.)*112.5),"inlay crosses side wall");
    }
    const auto& rails=Components(map,Section::Rail);
    double join=0.;
    for(int i=0;i<2952;++i)
    {
        const Instance& r=rails[i];
        const double angle=Promenade::RailPitch/Hall::Radius;
        V end=V{(std::cos(angle)-1.)*Hall::Rail,-std::sin(angle)*Hall::Rail}.yaw(r.yaw)+r.origin;
        V other=i==2951?Components(map,Section::Corner)[0].origin:rails[i+1].origin;
        join=std::max(join,(other-end).len());
        Expect(std::abs(Hall::Radial(r.origin)-Hall::Rail)<1.e-6,"off-radius post");
    }
    Expect(join<.0001,"rail gap");
    std::printf("%zu visible instances, %zu collision shapes. Worst rail joint %.9f cm.\n",art,physics,join);
}
void Walls(Store& map)
{
    double worst=1.e6,overlap=1.e6;
    // Test the actual scaled cube faces, including the corners, independently of Contains().
    for (int i=0;i<Hall::WallSlices;++i)
    {
        for(int j=0;j<=96;++j)
        {
            const double s=Hall::Start+(i+j/96.)*Hall::WallStep;
            for (int k=0;k<2;++k)
            {
                const auto& box=Components(map,k?Section::TempleBarrier:Section::RailBarrier)[i];
                const double r=k?Hall::Outside:Hall::Inside;
                const double sign=k?-1.:1.;
                const V outside=(Hall::Place(s,r-sign*4.,84.)-box.origin).yaw(-box.yaw);
                const V feet=(Hall::Place(s,r+sign*Hall::BodyPad,96.)-box.origin).yaw(-box.yaw);
                const V ext=box.scale*50.;
                Expect(std::abs(outside.x)<=ext.x && std::abs(outside.y)<=ext.y && std::abs(outside.z)<=ext.z,
                       "hole at an air-wall seam");
                const double spare=sign*feet.x-ext.x-Hall::BodyRadius;
                Expect(spare>=Hall::BodyPad-Hall::BodyRadius-1.1,"air-wall intrusion into capsule");
                worst=std::min(worst,spare);overlap=std::min(overlap,ext.y-std::abs(outside.y));
                const auto& floor=Components(map,Section::Ground)[i];
                V onFloor=(Hall::Place(s,r+sign*.5)-floor.origin).yaw(-floor.yaw);
                Expect(std::abs(onFloor.x)<=50.*floor.scale.x && std::abs(onFloor.y)<=50.*floor.scale.y
                       && std::abs(onFloor.z-50.*floor.scale.z)<.000001,"floor discontinuity");
            }
        }
    }
    for(int end=0;end<2;++end)
    {
        const auto& gate=Components(map,Section::EndBarrier)[end];
        for(int k=0;k<=128;++k)
        {
            const double r=Mix(Hall::Inside,Hall::Outside,k/128.);
            const double s=end?Hall::Hi(Hall::BodyPad):Hall::Lo(Hall::BodyPad);
            const V local=(Hall::Place(s,r,96.)-gate.origin).yaw(-gate.yaw);
            const V test=(Hall::Place(end?Hall::Hi(-7.):Hall::Lo(-7.),r,96.)-gate.origin).yaw(-gate.yaw);
            Expect(std::abs(local.y)>=gate.scale.y*50.+Hall::BodyPad-.01,"end stop interference");
            Expect(std::abs(test.x)<gate.scale.x*50. && std::abs(test.y)<gate.scale.y*50.,"open end");
        }
    }
    std::printf("Minimum body buffer %.4f cm, barrier segment end overlap %.4f cm.\n",worst,overlap);
}
void CloudParallax()
{
    // All viewing stations, from the rail to the column stop. The camera
    // orbits inside a closed layer at least 10,000 cm from its own origin.
    double extent=0.;
    const V initial=BankOrigin(Hall::Spawn());
    Expect((initial-V{-1712.9999,0.,323.}).len()<.0001,"bank opening alignment");
    for(int i=0;i<=Hall::WallSlices;++i)
    {
        const double s=Mix(Hall::Lo(Hall::BodyPad),Hall::Hi(Hall::BodyPad),double(i)/Hall::WallSlices);
        const auto centre=BankOrigin(Hall::Place(s,Hall::SpawnR));
        for(double r:{Hall::Inside+Hall::BodyPad,Hall::SpawnR,Hall::Outside-Hall::BodyPad})
        {
            const V feet=Hall::Place(s,r);
            Expect((BankOrigin(feet)-centre).len()<1.e-6,"cloud drift across promenade");
            for(int j=0;j<12;++j)
            {
                Walker w; w.zoomTarget=692.; w.pitch=w.desiredPitch=(j%3-1)*.698;
                w.Place(s,r,Turn*j/12.);
                const V offset=w.lens.eye-centre;
                extent=std::max(extent,offset.len());
                Expect(offset.len()<2750. && (BankOrigin(w.feet)-centre).len()<1.e-6,
                       "bank moved with orbit or lost clearance");
            }
        }
    }
    Walker w; w.Place(); w.FrameEntrance();
    for(int i=0;i<240;++i)
    {
        Controls c; c.toggle=i==0 || i==125;
        w.Advance(c,1./60.);
        Expect((BankOrigin(w.feet)-initial).len()<1.e-6,"V pulled the clouds");
        if(i==100) Expect((w.lens.eye-initial).len()>1190.,"lost depth between first and third");
    }
    std::printf("Cloud bank, max offset in the orbit sweep %.2f m.\n",extent*.01);
}
void Entrance()
{
    for(int hz:{24,30,48,60,90,120,144,240})for(int mode=0;mode<4;++mode)
    {
        Walker p;p.Place();p.FrameEntrance();
        const Lens start=p.lens;
        Expect((start.eye-V{-1712.9999,0.,323.}).len()<.0001,"entry camera mismatch");
        Expect(std::abs(start.yaw*Degrees+97.757848)<.0001&&std::abs(start.pitch*Degrees-7.490816)<.0001,
               "entry angle mismatch");
        double last=start.arm;
        Controls c;
        for(int i=0;i<hz*3;++i)
        {
            c.toggle=mode==1 && i==0;
            c.forward=mode==2?1.:0.;
            c.mouseRight=mode==3?263./hz:0.;
            p.Advance(c,1./hz);
            Expect(Hall::Contains(p.lens.eye,Hall::CameraPad),"intro camera escaped");
            Expect(p.lens.arm<=last+.00001,"opening move overshoot");
            Expect(std::abs(p.lens.headOpacity-p.lens.torsoOpacity)<.00001,"broken silhouette");
            last=p.lens.arm;
        }
        if(mode==0)Expect(std::abs(last-start.arm)<.0001,"idle camera drifting");
        if(mode==1)Expect(p.first && last<.001 && p.lens.legOpacity>.999 &&
                        std::abs(Wrap(start.yaw-p.lens.yaw))<.0001,"V on first frame lost heading or arms");
        if(mode==2)Expect(std::abs(last-555.)<.01,"did not pull in to third-person distance");
        if(mode==3)
        {
            const double delta=3.*263.*.115*Radians;
            Expect(std::abs(Wrap(p.desiredYaw-start.yaw)-delta)<.00001,"raw mouse counts lost");
            Expect(std::abs(Wrap(p.yaw-p.desiredYaw))<.007,"excessive mouse smoothing delay");
            for(int k=0;k<hz/2;++k)p.Advance({},1./hz);
            Expect(std::abs(Wrap(p.yaw-start.yaw)-delta)<.00001,"opening stole manual orientation");
        }
    }
}
void Guardian(const std::string& path)
{
    std::ifstream f(path,std::ios::binary);
    std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
    CloudSerpent clip;
    Expect(data.size()>1000,"no motion data");if(data.size()<1000)return;
    Expect(!clip.Load(data.data(),data.size()-1),"truncated file");
    data[0]^=1u;Expect(!clip.Load(data.data(),data.size()),"bad signature");data[0]^=1u;
    data[31]=7;Expect(!clip.Load(data.data(),data.size()),"hidden bytes after joint name");data[31]=0;
    auto exchangeHead=[&data](){std::swap_ranges(data.begin()+16,data.begin()+52,data.begin()+52);};
    exchangeHead();
    Expect(!clip.Load(data.data(),data.size()),"wrong audio or gaze joint");exchangeHead();
    auto corrupted=data;
    std::fill(corrupted.end()-16,corrupted.end(),0u);
    Expect(!clip.Load(corrupted.data(),corrupted.size()) && !clip.IsReady(),"zero rotation in last key");
    Expect(clip.Load(data.data(),data.size()),"clip header or samples");
    CloudSerpent::Palette a{},b{};
    const double invalid=std::numeric_limits<double>::quiet_NaN();
    Expect(!clip.Sample(invalid,a),"invalid animation time");
    Encounter test;
    test.Update(invalid,Hall::Spawn());
    test.Update(.2,{invalid,0.,0.});
    Expect(test.local==-Encounter::StartDelay && !test.visible && !test.call && !test.surge,"invalid cue or position");
    double peak=0.,step=0.;
    for(int i=0;i<=4800;++i)
    {
        const double t=i/240.;
        Expect(clip.Sample(t,a),"sample");
        for(int k=0;k<clip.BoneCount;++k)
        {
            const V p=a[k].point(clip.joints[k].pivot);
            Expect(p.finite() && std::abs(a[k].q.dot(a[k].q)-1.)<1.e-6,"invalid motion");
            if(i>0)step=std::max(step,(p-b[k].point(clip.joints[k].pivot)).len());
            if(i==0||i==4800)Expect(p.z< -9500.,"unhidden first or final joint");
            peak=std::max(peak,p.z);
        }
        b=a;
    }
    Expect(peak>3900. && step<56.,"path shape or excessive speed");
    Encounter e;int calls=0,onsets=0;
    for(int i=0;i<60*200;++i)
    {
        e.Update(1./60.,Hall::Spawn());calls+=e.call?1:0;onsets+=e.surge?1:0;
    }
    Expect(e.number==3&&calls==3&&onsets==3,"duplicate or missing event");
    for(int i=0;i<60*90;++i)e.Update(1./60.,Hall::Place(50000.,Hall::SpawnR));
    Expect(!e.visible && e.number==3,"out-of-range action");
    std::printf("Guardian %d bones x %d samples, max joint height %.3f m. Calls %d.\n",
                clip.BoneCount,clip.FrameCount(),peak*.01,calls);
}
}
int main(int argc,char** argv)
{
    Store world=World();
    if(argc>=2 && std::string(argv[1])=="--layout"){Export(world,std::cout);return 0;}
    Geometry(world);Walls(world);Entrance();CloudParallax();
    Guardian(argc>=2?argv[1]:"Content/YunQueMotion/Chizun.yqm");
    std::printf("Checks %llu. Failed assertions %d\n",checks,failures);
    return failures?EXIT_FAILURE:EXIT_SUCCESS;
}
