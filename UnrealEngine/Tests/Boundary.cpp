// Tangential speed varies continuously when pushing against a wall. The
// steady walk/sprint tests do not catch gait problems at intermediate speeds.
#include "../Source/YunQue/Logic/YQRig.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace YQ;

namespace
{
int errors=0,trials=0;
unsigned long long slides=0,turns=0;
double longest=0.,flatRatio=0.,trim=1.e6,side=1.e6,ends=1.e6,ankles=1.e6;
void Expect(bool ok,const char* description)
{
    if(!ok && ++errors<=10)
        std::fprintf(stderr,"Case %d, frame %llu / %llu, %s\n",trials,slides,turns,description);
}

void Slide(bool first,bool sprint,bool right,int angle,int direction)
{
    constexpr int hz=120;
    Walker w;
    w.first=first;
    const double radius=right?Hall::Outside-Hall::BodyPad:Hall::Inside+Hall::BodyPad;
    const double input=Pi*direction/4.;
    const double yaw=(right?1.:-1.)*angle*Radians-input;
    w.Place(Hall::SpawnS,radius,yaw);
    Controls keys;
    keys.forward=std::round(std::cos(input));
    keys.right=std::round(std::sin(input));
    keys.sprint=sprint;
    const double tangent=(sprint?w.tune.sprintSpeed:w.tune.walkSpeed)*std::cos(angle*Radians);
    V last[4]{};
    double chain[4]{},travel=0.,slip=0.;
    int events=0;
    for(int k=-hz;k<3*hz;++k)
    {
        w.Advance(keys,1./hz);
        if(k<-1) continue;
        Pose p;
        p.Sample(w);
        if(k>=0)
        {
            ++slides;
            Expect(std::abs(w.speed-tangent)<.002,"wrong tangent speed");
            Expect(std::abs(Hall::Radial(w.feet)-radius)<.002,"escaped slide radius");
            Expect(Hall::Contains(w.lens.eye,Hall::CameraPad),"camera went through wall");
            events+=w.stepEvents;
        }
        for(int j=0;j<4;++j)
        {
            const Step& f=p.foot[j/2];
            const V local=f.ankle+f.angle*V{j%2?18.1:-9.4,0.,-8.72};
            const V at=w.feet+local.yaw(w.face);
            const V was=last[j];
            last[j]=at;
            if(k<0) continue;
            const double d=(was-at).flat().len();
            if(at.z<.30 && was.z<.30)
            {
                chain[j]+=d;
                longest=std::max(longest,chain[j]);
            }
            else chain[j]=0.;
            if(at.z<.13 && was.z<.13 && f.heel<.13 && f.toe<.13)
            {
                travel+=tangent/hz;
                slip+=d;
            }
        }
    }
    if(tangent>16.)
    {
        Expect(events>2 && travel>2.,"no sustained foot contact during a wall slide");
        Expect(slip<=.0045*travel,"planted sole sliding across paving");
        flatRatio=std::max(flatRatio,slip/std::max(.001,travel));
    }
    ++trials;
}

// Sample rigid tips and conservative boot landmarks from SK_Xuanyi in reference
// centimetres. Use the game pose, including articulation of the last silk link.
struct Witness {int joint;V source;};
constexpr std::array<Witness,16> Markers{{
    {FootL,{19.9,-10.1,1.3}}, {FootL,{-9.99,-10.1,.35}},
    {FootR,{19.9,10.1,1.3}}, {FootR,{-9.99,10.1,.35}},
    {HandL,{9.22,-21.62,75.3}}, {HandR,{9.22,21.62,75.3}},
    {Stream0+5,{-17.21,-3.87,22.39}}, {Stream1+5,{-18.28,10.82,38.34}},
    {Stream2+5,{-16.64,-7.09,45.0}}, {Stream3+5,{-17.14,7.67,10.94}},
    {Tail+3,{-21.8,5.18,109.75}}, {Tail+3,{-21.8,-5.18,109.75}},
    {ApronL,{20.44,-11.92,59.53}}, {ApronR,{20.44,11.93,59.53}},
    {FootL,{18.1,-10.1,.08}}, {FootR,{18.1,10.1,.08}}
}};

void Corners()
{
    std::mt19937 rng(13786);
    auto range=[&rng]() {return double(rng())/rng.max();};
    for(int caseId=0;caseId<1024;++caseId)
    {
        Walker w;
        w.first=caseId%3!=0;
        const bool atStart=(caseId%2)==0;
        const double start=atStart?Hall::Lo(Hall::BodyPad):Hall::Hi(Hall::BodyPad);
        const double radius=caseId%6<2?Hall::Inside+Hall::BodyPad:
                         (caseId%6<4?Hall::Outside-Hall::BodyPad:Hall::SpawnR);
        const double station=atStart?Hall::Start:Hall::End;
        const V inward=Hall::Forward(station)*(atStart?1.:-1.);
        w.Place(start,radius,Turn*range());
        w.phase=range();
        w.time=60.*range();
        if(caseId%7==0)w.tune.sprintSpeed=750.;
        Controls keys;
        int next=0;
        for(int k=0;k<180;++k)
        {
            ++turns;
            if(k==next)
            {
                keys.forward=int(rng()%3)-1;
                keys.right=int(rng()%3)-1;
                keys.sprint=rng()%5!=0;
                next=k+3+int(rng()%39);
            }
            keys.toggle=rng()%71==0;
            keys.mouseRight=k%37==34?1450.*(2.*range()-1.):26.*std::sin(4.31*w.time);
            w.Advance(keys,1./60.);
            Pose p;
            p.Sample(w);
            Expect(Hall::Contains(w.feet,Hall::BodyPad) && Hall::Contains(w.lens.eye,Hall::CameraPad),
                   "escaped a corner");
            ankles=std::min(ankles,(p.foot[0].ankle-p.foot[1].ankle).len());
            for(const Witness& m:Markers)
            {
                const V at=w.feet+p.bones[m.joint].point(m.source).yaw(w.face);
                const V relative=at-Hall::Center();
                const double r=relative.flat().len();
                if(at.z<=12.)trim=std::min(trim,r-Hall::Rail-44.01);
                if(at.z<141.3)side=std::min(side,r-Hall::Rail-17.64);
                side=std::min(side,Hall::Radius-r-483.61);
                ends=std::min(ends,relative.dot(inward)-(at.z>110.?45.65:36.87));
            }
        }
    }
    Expect(ankles>10.5,"ankles crossed while braking");
    Expect(trim>1. && side>2. && ends>2.,"costume touched architectural bounds");
}
}
int main()
{
    for(bool eye : {false,true})for(bool sprint : {false,true})for(bool right : {false,true})
        for(int direction=0;direction<8;++direction)
            for(int angle=0;angle<90;++angle)Slide(eye,sprint,right,angle,direction);
    Expect(longest<2.25,"single planted contact slid too far");
    Corners();
    std::printf("Boundary %d directions and speeds, %llu steady frames, %llu corner frames\n",
                trials,slides,turns);
    std::printf("Max rolling slip %.3f cm, flat slip above 16 cm/s %.4f %%\n",longest,100.*flatRatio);
    std::printf("Witness clearance, coping %.3f cm, radial %.3f cm, returns %.3f cm, ankles %.3f cm\n",
                trim,side,ends,ankles);
    std::printf("Failed assertions %d\n",errors);
    return errors?EXIT_FAILURE:EXIT_SUCCESS;
}
