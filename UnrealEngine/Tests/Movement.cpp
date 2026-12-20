// No editor or test substitutes involved. This includes the exact runtime simulation.
#include "../Source/YunQue/Logic/YQRig.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <set>
#include <limits>
using namespace YQ;

namespace
{
unsigned long long sampleCount=0;
int failures=0;
double lowestHeel=100.,lowestToe=100.,maxJointError=0.,maxBob=0.,maxRoll=0.;
double shortest=1.e9,longest=0.,lowestHip=100.,highestHip=0.;
void Expect(bool ok,const char* detail)
{
    if (!ok)
    {
        if (++failures<9) std::fprintf(stderr,"FAILED at sample %llu: %s\n",sampleCount,detail);
    }
}
void Validate(const Walker& w,bool anatomy=true)
{
    ++sampleCount;
    const Lens& v=w.lens;
    Expect(Hall::Contains(w.feet,Hall::BodyPad),"capsule escaped from walk band");
    Expect(Hall::Contains(v.eye,Hall::CameraPad),"view escaped from walk band");
    Expect(v.eye.z>28.8,"view under floor");
    Expect(v.arm>=-.0001 && v.arm<=(w.initial>0.?1276.:717.),"camera arm outside limits");
    Expect(std::abs(w.feet.z)<1.e-9,"feet left ground");
    Expect(w.speed<=w.tune.sprintSpeed+.0001,"diagonal boost");
    Expect(v.fov>59.2 && v.fov<91.,"lens value");
    Expect(std::isfinite(v.yaw) && std::isfinite(v.pitch),"bad orientation");
    Expect(v.headOpacity>=0. && v.headOpacity<=1.00001,"invalid fade");
    const V mid=Mix(v.pivot,v.eye,.5);
    Expect(Hall::Contains(mid,Hall::CameraPad),"view segment through railing");
    maxBob=std::max(maxBob,std::abs(v.weave));
    maxRoll=std::max(maxRoll,std::abs(v.roll)*Degrees);
    shortest=std::min(shortest,v.arm);
    longest=std::max(longest,v.arm);
    if (!anatomy) return;
    Pose p;
    p.Sample(w);
    lowestHip=std::min(lowestHip,p.hips.z);highestHip=std::max(highestHip,p.hips.z);
    for (const Skin& k : p.bones)
    {
        Expect(k.t.finite() && std::abs(k.q.dot(k.q)-1.)<1.e-7,"bad skin delta");
    }
    for (int i=0;i<2;++i)
    {
        const int thigh=ThighL+7*i;
        const Step& f=p.foot[i];
        lowestHeel=std::min(lowestHeel,f.heel);lowestToe=std::min(lowestToe,f.toe);
        const V actual=p.bones[thigh+1].point(Pivot(thigh+2));
        const double d=(actual-f.ankle).len();
        maxJointError=std::max(maxJointError,d);
        if (d>.002 && failures<8) std::fprintf(stderr,
            "   joint error %.6g cm, speed %.6f phase %.6f dir %.5f %.5f gait %.6f hip %.6f\n",
            d,w.speed,w.phase,w.localX,w.localY,w.running,p.hips.z);
        Expect(d<.002,"shin does not meet ankle");
        Expect(f.heel>=-.005 && f.toe>=-.005,"heel or toe below surface");
    }
}
void AxisCases()
{
    // A sustained W follows the corridor even past 180 degrees of arc.
    for (int direction : {-1,1})
    {
        Walker w;
        w.Place(direction>0?Hall::Lo(Hall::BodyPad):Hall::Hi(Hall::BodyPad),Hall::SpawnR);
        Controls c; c.forward=direction; c.sprint=true;
        for (int j=0;j<31800;++j) {w.Advance(c,1./30.);Validate(w,j%11==0);}
        const double s=Hall::Chainage(w.feet);
        const double expected=direction>0?Hall::Hi(Hall::BodyPad):Hall::Lo(Hall::BodyPad);
        Expect(std::abs(s-expected)<.05,"failed end-to-end traversal");
        Expect(w.speed<.01 && w.moving<.01,"walking animation playing at end stop");
        Expect(std::abs(Hall::Radial(w.feet)-Hall::SpawnR)<.025,"radial drift over full arc");
        std::printf("Arc %d   %.3f m, radial drift %.6f mm, stopped speed %.4f\n",
                    direction,w.distance*.01,(Hall::Radial(w.feet)-Hall::SpawnR)*10.,w.speed);
    }
    for (int lateral : {-1,1})
    {
        Walker w;w.Place();Controls c;c.right=lateral;c.sprint=true;
        for(int j=0;j<360;++j) {w.Advance(c,1./60.);Validate(w);}
        const double radius=Hall::Radial(w.feet);
        const double stop=lateral<0?Hall::Inside+Hall::BodyPad:Hall::Outside-Hall::BodyPad;
        Expect(std::abs(radius-stop)<.001,"wrong side of drum");
        Expect(w.speed<.01,"vibration at wall");
        c.forward=1.;
        for(int j=0;j<600;++j) {w.Advance(c,1./60.);Validate(w);}
        Expect(w.speed>400.,"diagonal slide got stuck");
    }
}
void LensCases()
{
    for (int hz : {24,30,60,90,120,144,165,240})
    {
        Walker w;
        w.Place();
        Expect(!w.first && w.lens.arm>540.,"not default third person");
        Controls c;
        double peak=0.;
        for (int i=0;i<hz*2;++i)
        {
            const double old=w.lens.arm;
            c.toggle=(i==0 || i==hz);
            w.Advance(c,1./hz);
            Validate(w);
            peak=std::max(peak,std::abs(old-w.lens.arm));
            if (i<hz) Expect(w.lens.arm<=old+.0001,"pull in reversed");
            else Expect(w.lens.arm>=old-.0001,"pull back reversed");
            if (i==hz-1) Expect(w.lens.arm<.1 && w.lens.headOpacity==0.,"inside hat");
            if (i==hz/4) Expect(w.lens.arm>61. && w.lens.arm<176.,"switch took wrong time");
        }
        Expect(peak<148.,"abrupt V step");
        Expect(w.lens.arm>554. && w.lens.headOpacity>.999,"third person did not return");
        const V at=w.feet; const double heading=w.face;
        c.mouseRight=1450./hz; c.mouseUp=-238./hz; c.toggle=false;
        for (int i=0;i<hz;++i) {w.Advance(c,1./hz);Validate(w);}
        c={};
        for (int i=0;i<hz;++i) w.Advance(c,1./hz);
        Expect((w.feet-at).len()<.00001 && std::abs(w.face-heading)<1.e-5,"orbit moved idle actor");
        Expect(std::abs(Wrap(w.yaw-heading)-1450.*.115*Radians)<1.e-6,"frame dependent mouse travel");
        c.forward=1.;c.right=1.;c.sprint=true;
        w.Place();
        for (int i=0;i<hz;++i)
        {
            c.toggle=(i%7)==0;
            w.Advance(c,1./hz); Validate(w);
        }
        Expect(w.speed>630. && w.speed<=635.001,"sprint speed");
        std::printf("View %3d Hz    peak step %.3f cm, diagonal %.3f cm/s\n",hz,peak,w.speed);
    }
    // Reversing in the middle retains spring velocity and the current lens direction.
    Walker w; w.Place();
    for (int i=0;i<350;++i)
    {
        Controls c; c.toggle=(i==0||i==12||i==39||i==53||i==65);
        const V prev=w.lens.eye;
        w.Advance(c,1./120.);
        Validate(w);
        Expect((w.lens.eye-prev).len()<27.,"discontinuous rapid V reversal");
    }
    Expect(w.first && w.lens.arm<.02,"V parity");
    // The first event can arrive before the first positive time sample.
    Walker z; z.Place(); z.FrameEntrance();
    const Lens opening=z.lens;
    Controls tap; tap.toggle=true;
    z.Advance(tap,0.);
    Expect(z.first && z.Blend()==0. && !z.openingHeld && z.openingFree,"missed V before first tick");
    for(int i=0;i<120;++i)
    {
        z.Advance({},1./60.);
        Validate(z);
        Expect(std::abs(Wrap(z.lens.yaw-opening.yaw))<1.e-6 &&
               std::abs(z.lens.pitch-opening.pitch)<1.e-6,"view moved after initial V");
    }
    Expect(z.initial==0. && z.lens.arm<.005,"opening held during V");
    z.Advance(tap,0.);
    for(int i=0;i<90;++i)z.Advance({},1./60.);
    Expect(!z.first && std::abs(z.lens.arm-555.)<.005,"returned to stale opening shot");
    const double invalid=std::numeric_limits<double>::quiet_NaN();
    const Controls broken{invalid,-invalid,invalid,invalid,invalid,false,false};
    z.Advance(broken,1./60.);
    z.Advance(tap,invalid);
    Validate(z);
    Expect(!z.first && z.speed==0. && z.zoomTarget==555.,"invalid input affected solver");
}
void TuningCases()
{
    constexpr Tuning defaults{};
    const double infinity=std::numeric_limits<double>::infinity();
    for (double bad:{std::numeric_limits<double>::quiet_NaN(),infinity,-infinity})
    {
        for (int field=0;field<5;++field)
        {
            Walker broken,reference;
            double* values[]={&broken.tune.lookDegrees,&broken.tune.walkSpeed,&broken.tune.sprintSpeed,
                              &broken.tune.motion,&broken.tune.viewTravel};
            *values[field]=bad;
            broken.Place();broken.FrameEntrance();
            reference.Place();reference.FrameEntrance();
            for (int k=0;k<120;++k)
            {
                const Controls c{1.,k>55?1.:0.,3.,-2.,0.,k>=30,k==41 || k==72};
                *values[field]=bad; // mirrors the game reading the setting on each tick
                broken.Advance(c,1./60.);
                reference.Advance(c,1./60.);
                Expect((broken.feet-reference.feet).len()<1.e-6,"invalid parameter moved player");
                Expect((broken.lens.eye-reference.lens.eye).len()<1.e-6,"invalid parameter moved eye");
                Expect(std::abs(broken.Blend()-reference.Blend())<1.e-9,"invalid parameter changed dolly");
            }
        }
    }
    Walker w;
    w.tune={-8.,0.,1.e9,4.,9.,true};
    w.Advance({},0.);
    Expect(w.tune.lookDegrees==.01 && w.tune.walkSpeed==100. && w.tune.sprintSpeed==750. &&
           w.tune.motion==1.5 && w.tune.viewTravel==.95 && w.tune.reverseY,"setting limits");
    w.tune={1.e9,550.,-1.,-1.,-2.,defaults.reverseY};
    w.Advance({},1./60.);
    Expect(w.tune.lookDegrees==1. && w.tune.walkSpeed==280. && w.tune.sprintSpeed==340. &&
           w.tune.motion==0. && w.tune.viewTravel==.31 && !w.tune.reverseY,"opposite setting limits");
    std::printf("Tuning: 15 non-finite settings over 1800 ticks and both clamp limits checked\n");
}
void Fuzz()
{
    std::mt19937 rng(144175036);
    std::uniform_real_distribution<double> un(0.,1.);
    auto random1=[&](){return 2.*un(rng)-1.;};
    for(int stage=0;stage<18;++stage)
    {
        Walker w;Controls c;
        for(int j=0;j<7600;++j)
        {
            if (j%400==0)
            {
                const int e=static_cast<int>(rng()%4);
                const double s=e==0?Hall::Lo(Hall::BodyPad):e==1?Hall::Hi(Hall::BodyPad):Mix(Hall::Start,Hall::End,un(rng));
                const double r=(rng()%2==0?Hall::Inside+Hall::BodyPad:Hall::Outside-Hall::BodyPad);
                w.Place(s,r,random1()*Pi);
            }
            if (j%19==0)
            {
                c.forward=static_cast<int>(rng()%3)-1; c.right=static_cast<int>(rng()%3)-1;
                c.sprint=un(rng)<.56;
            }
            c.toggle=un(rng)<.035;
            c.wheel=un(rng)<.016?random1()*7.:0.;
            c.mouseRight=random1()*(un(rng)<.032?1400.:36.);
            c.mouseUp=random1()*(un(rng)<.032?1180.:24.);
            const double dt=(j%211==0)?.85:1./(15.+un(rng)*211.);
            w.Advance(c,dt);Validate(w);
        }
    }
}
}

int main()
{
    std::set<std::string> unique;
    for (const auto* name:Names) if(name)unique.emplace(name);
    Expect(unique.size()==Count,"duplicate bone names");
    AxisCases();LensCases();TuningCases();Fuzz();
    std::printf("Samples %llu    bob <= %.4f cm    roll <= %.4f degrees\n",sampleCount,maxBob,maxRoll);
    std::printf("Lens %.4f to %.4f cm    pelvis %.4f to %.4f cm\n",shortest,longest,lowestHip,highestHip);
    std::printf("Heel %.5f cm   toe %.5f cm   largest IK error %.7f cm\n",lowestHeel,lowestToe,maxJointError);
    std::printf("Failed assertions %d\n",failures);
    return failures?EXIT_FAILURE:EXIT_SUCCESS;
}
