// Kinematic regression. Distinguish feet moving through the air, rolling contact
// on the heel or toe, and a weight-bearing sole planted flat on the stone.
#include "../Source/YunQue/Logic/YQRig.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
using namespace YQ;

namespace
{
int errors=0, reversals=0, strides=0;
unsigned long long samples=0;
double maxRollSlip=0.,maxFlatSlip=0.,maxAnkleSpeed=0.,closest=1.e6;
struct Axes {double front,side;};
constexpr std::array<Axes,9> Directions{{{1.,0.},{1.,1.},{0.,1.},{-1.,1.},
                                         {-1.,0.},{-1.,-1.},{0.,-1.},{1.,-1.},{0.,0.}}};

void Expect(bool ok,const char* what)
{
    if (!ok && ++errors<=12)
        std::fprintf(stderr,"Failure, sample %llu, %s\n",samples,what);
}

Controls Input(int axis,bool dash)
{
    Controls c;
    c.forward=Directions[axis].front;
    c.right=Directions[axis].side;
    c.sprint=dash;
    return c;
}

void Planted(bool eye,bool dash,int direction,int hz)
{
    Walker w;
    w.first=eye;
    // Slight asymmetry gives a little extra room on the side we are about to cross.
    w.Place(Hall::SpawnS,(Hall::Inside+Hall::Outside)*.5-728.*Directions[direction].side);
    const Controls keys=Input(direction,dash);
    V previous[4]{};
    double chain[4]{};
    int lastSample=-1;
    double flatTravel=0.,flatSlip=0.,contactDistance=0.,contactSlip=0.,worst=0.;
    for(int i=0;i<2*hz+hz/3;++i)
    {
        ++samples;
        w.Advance(keys,1./hz);
        if (w.stepEvents>0)
        {
            const int sample=w.Footstep(lastSample);
            Expect(w.stepEvents==1 && sample>=0 && sample<8 && sample!=lastSample,"step sample selection");
            Expect((sample&1)==(w.phase>=.5?1:0),"footstep on wrong side");
            lastSample=sample;
        }
        Pose pose;
        pose.Sample(w);
        if (i>=hz) Expect(w.speed>(dash?634.:214.),"sample hit a wall");
        for(int foot=0;foot<2;++foot)
        {
            const Step& f=pose.foot[foot];
            for(int end=0;end<2;++end)
            {
                const int slot=2*foot+end;
                const V sole=f.ankle+f.angle*V{end?18.1:-9.4,0.,-8.72};
                const V at=w.feet+sole.yaw(w.face);
                const V last=previous[slot];
                previous[slot]=at;
                if (i<hz) continue;
                const double drift=(at-last).flat().len();
                if (at.z<.30 && last.z<.30)
                {
                    contactDistance+=w.speed/hz;
                    contactSlip+=drift;
                    chain[slot]+=drift;
                    worst=std::max(worst,chain[slot]);
                }
                else chain[slot]=0.;
                if (at.z<.13 && last.z<.13 && f.heel<.13 && f.toe<.13)
                {
                    flatTravel+=w.speed/hz;
                    flatSlip+=drift;
                }
            }
        }
    }
    Expect(flatTravel>8. && contactDistance>45.,"insufficient ground contact");
    Expect(flatSlip<.004*flatTravel,"flat sole skated");
    Expect(contactSlip<.026*contactDistance,"rolling heel or toe detached");
    Expect(worst<2.2,"large slip in one contact");
    maxRollSlip=std::max(maxRollSlip,worst);
    maxFlatSlip=std::max(maxFlatSlip,flatSlip/std::max(flatTravel,.01));
    ++strides;
}

void Cut(bool eye,bool dash,int from,int to,int phase,int hz)
{
    Walker w;
    w.first=eye;
    w.Place(Hall::SpawnS,.5*(Hall::Outside+Hall::Inside));
    w.phase=.193*phase;
    V last[2]{};
    double oldHeight=0.;
    for(int i=-hz*3/5;i<hz*7/10;++i)
    {
        ++samples;
        const double angle=w.face;
        w.Advance(Input(i<0?from:to,dash),1./hz);
        Pose p;
        p.Sample(w);
        const double gap=(p.foot[0].ankle-p.foot[1].ankle).len();
        closest=std::min(closest,gap);
        Expect(gap>11.25,"ankles crossed");
        for(int f=0;f<2;++f)
        {
            const V at=w.feet+p.foot[f].ankle.yaw(w.face);
            if (i>=0)
            {
                const double speed=(at-last[f]).len()*hz;
                maxAnkleSpeed=std::max(maxAnkleSpeed,speed);
                Expect(speed<(dash?1480.:1040.),"discontinuous ankle movement");
                Expect(std::abs(p.hips.z-oldHeight)*hz<176.,"pelvis popped");
                Expect(std::abs(Wrap(w.face-angle))*hz<8.75,"body spun too quickly");
                Expect(p.foot[f].toe>=.06 && p.foot[f].heel>=.06,"sole below ground");
            }
            last[f]=at;
        }
        oldHeight=p.hips.z;
    }
    if (to==8) Expect(w.speed<.01 && w.moving<.005,"braking never ended");
    ++reversals;
}
}
int main()
{
    for(bool eye : {false,true}) for(bool dash : {false,true})
    {
        for(int direction=0;direction<8;++direction)
        {
            for(int hz : {60,120,240}) Planted(eye,dash,direction,hz);
            for(int hz : {60,240}) for(int to=0;to<=8;++to)
            {
                if (direction==to) continue;
                for(int phase=0;phase<5;++phase) Cut(eye,dash,direction,to,phase,hz);
            }
        }
    }
    std::printf("Footwork %d steady runs, %d direction changes or stops, %llu poses\n",strides,reversals,samples);
    std::printf("Largest rolling slip %.3f cm, flat slip ratio %.4f %%, minimum ankle separation %.3f cm\n",
                maxRollSlip,100.*maxFlatSlip,closest);
    std::printf("Peak ankle speed %.3f m/s. Failed assertions %d\n",maxAnkleSpeed*.01,errors);
    return errors?EXIT_FAILURE:EXIT_SUCCESS;
}
