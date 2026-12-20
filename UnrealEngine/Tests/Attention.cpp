// Eye lead, delayed head turn, return from a fly-by and strict camera independence.
#include "../Source/YunQue/Logic/YQRig.h"
#include "../Source/YunQue/Logic/YQEncounter.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using namespace YQ;
int failures=0, frames=0;
double largestYaw=0.,largestRise=0.,fastest=0.,residual=0.;
void Expect(bool ok,const char* note)
{
    if(!ok && ++failures<=10)std::fprintf(stderr,"FAIL  %s\n",note);
}
void Inspect(const Walker& w,const Attention& a)
{
    ++frames;
    Pose p; p.Sample(w,a);
    const V head=p.bones[Head].point(Pivot(Head));
    Expect(head.finite() && std::abs(p.bones[Head].q.dot(p.bones[Head].q)-1.)<1.e-6,"head transform");
    for(int eye : {int(GazeL),int(GazeR)})
    {
        const V socket=p.bones[Head].point(Pivot(eye));
        const V eyeball=p.bones[eye].point(Pivot(eye));
        Expect((socket-eyeball).len()<=.0261,"eye left the socket");
    }
    Expect(std::abs(a.neckSide.x)<.463 && std::abs(a.neckUp.x)<.173,"neck angle");
    Expect(std::abs(a.irisSide.x)<.120 && std::abs(a.irisUp.x)<.065,"iris travel");
    Expect(a.interest.x>=0. && a.interest.x<=1.00001 && !a.supplied,"focus");
}
void Flight(int hz,const CloudSerpent& clip)
{
    Walker w; w.Place(); w.FrameEntrance();
    Walker reference=w;
    Attention a;
    CloudSerpent::Palette key{};
    const double dt=1./hz;
    for(int k=0;k<=22*hz;++k)
    {
        const double t=k*dt;
        if(k<20*hz)
        {
            Expect(clip.Sample(t,key),"flight interpolation");
            a.Notice(key[1].point(clip.joints[1].pivot));
        }
        const double was=a.neckSide.x;
        w.Advance({},dt); a.Update(w,dt);
        reference.Advance({},dt);
        const auto& view=reference.lens;
        Expect((view.eye-w.lens.eye).len()==0. && view.pitch==w.lens.pitch && view.yaw==w.lens.yaw
               && reference.face==w.face,"attention took the view");
        if(k<=hz || k>=18*hz) Expect(a.interest.x<.0001,"submerged dragon");
        if(k==hz*9) Expect(a.neckSide.x<-.39 && a.neckUp.x>.13 && a.irisSide.x<-.09,"missed fly-by");
        largestYaw=std::max(largestYaw,std::abs(a.neckSide.x));
        largestRise=std::max(largestRise,a.neckUp.x);
        fastest=std::max(fastest,std::abs(a.neckSide.x-was)*hz);
        Inspect(w,a);
    }
}
void Photograph(int hz,int side)
{
    Walker w; w.zoomTarget=126.; w.Place();
    w.yaw=w.desiredYaw=Wrap(w.face+Pi+.253*side);
    w.UpdateLens(0.);
    const double dt=1./hz;
    const V initial=w.feet;
    const double direction=w.face;
    Attention a;
    for(int k=0;k<2*hz;++k)
    {
        w.Advance({},dt);
        a.Update(w,dt);
        if(k==0)
        {
            Expect(a.irisSide.x*side>a.neckSide.x*side && a.neckSide.x*side>0.,"eye lead");
            Expect(std::abs(a.irisSide.x)<.108,"instant eye jump");
        }
        Inspect(w,a);
    }
    const V local=(w.lens.eye-w.feet-Z*167.3-X.yaw(w.face)*10.2).yaw(-w.face);
    const double miss=std::abs(std::atan2(local.y,local.x)-a.neckSide.x-a.irisSide.x);
    residual=std::max(residual,miss);
    Expect(miss<.002 && a.interest.x>.995,"portrait aim");
    Expect((w.feet-initial).len()<1.e-6 && w.face==direction,"body spun during portrait");
    for(int k=0;k<4*hz;++k)
    {
        Controls c; c.toggle=(k==0);
        c.forward=k>hz?1.:0.; c.sprint=k>hz;
        w.Advance(c,dt);
        a.Notice(w.feet+X.yaw(w.face+.4)*3510.+Z*515.);
        a.Update(w,dt);
        Inspect(w,a);
        if(k>=2*hz) Expect(a.interest.x<.0001 && std::abs(a.neckSide.x)<.0001,"first person interference");
    }
}
void Wall(int hz)
{
    Walker w; w.Place(Hall::SpawnS,Hall::Inside+Hall::BodyPad);
    const double dt=1./hz;
    Attention a;
    for(int k=0;k<5*hz;++k)
    {
        Controls c; c.mouseRight=165.*dt/w.tune.lookDegrees;
        w.Advance(c,dt);
        a.Notice(w.feet-X.yaw(w.face)*5000.+Z*1100.);
        a.Update(w,dt);
        Expect(a.interest.x==0. && a.neckSide.x==0.,"wall or unseen visitor attracted a glance");
        Inspect(w,a);
    }
}
}
int main()
{
    std::ifstream file("Content/YunQueMotion/Chizun.yqm",std::ios::binary);
    const std::vector<char> raw{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
    YQ::CloudSerpent clip;
    if(!clip.Load(reinterpret_cast<const std::uint8_t*>(raw.data()),raw.size()))
    {
        std::fprintf(stderr,"Run from the YunQue directory with Chizun.yqm present.\n");
        return 1;
    }
    YQ::Walker idle;idle.Place();
    YQ::Attention gaze;
    gaze.Notice(idle.feet+YQ::V{25.,-590.,155.});
    gaze.Update(idle,std::numeric_limits<double>::quiet_NaN());
    Expect(gaze.supplied && gaze.interest.x==0.,"corrupt clock changed attention");
    gaze.Update(idle,1./60.);
    Expect(!gaze.supplied && std::isfinite(gaze.irisSide.x) && gaze.interest.x>0.,"gaze did not recover");
    for(int hz : {24,30,60,90,120,144,165,240})
    {
        Flight(hz,clip); Photograph(hz,-1); Photograph(hz,1); Wall(hz);
    }
    Expect(fastest<2.45,"abrupt visitor response");
    std::printf("Attention %d frames. Peak neck yaw %.2f deg, rise %.2f deg, response %.2f deg/s.\n",
                frames,largestYaw*YQ::Degrees,largestRise*YQ::Degrees,fastest*YQ::Degrees);
    std::printf("Settled portrait yaw error %.5f deg. Failed assertions %d\n",residual*YQ::Degrees,failures);
    return failures?1:0;
}
