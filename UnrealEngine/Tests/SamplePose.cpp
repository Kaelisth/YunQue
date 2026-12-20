// Write deformation matrices and lens samples from the same simulation as the game.
// Example  PoseProbe walk 2.0 60 >walk.csv
#include "../Source/YunQue/Logic/YQRig.h"
#include "../Source/YunQue/Logic/YQEncounter.h"
#include <iterator>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <cstdlib>
#include <string>
using namespace YQ;
void WriteVector(V p)
{
    std::cout<<','<<p.x<<','<<p.y<<','<<p.z;
}
int main(int argc,char** argv)
{
    const std::string action=argc>1?argv[1]:"walk";
    const double end=argc>2?std::atof(argv[2]):1.;
    const double hz=argc>3?std::atof(argv[3]):60.;
    if(hz<1. || hz>1000. || end>60. || end<0.)return 1;
    Walker p; p.Place();
    CloudSerpent visitor;
    CloudSerpent::Palette motion{};
    if (action=="guardian")
    {
        std::ifstream stream("Content/YunQueMotion/Chizun.yqm",std::ios::binary);
        const std::vector<char> data{std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
        if (!visitor.Load(reinterpret_cast<const std::uint8_t*>(data.data()),data.size()))return 2;
    }
    if (action=="portrait"){p.zoomTarget=126.;p.Place();}
    if (action=="entry" || action=="firstlook" || action=="guardian") p.FrameEntrance();
    std::cout<<std::setprecision(12);
    std::cout<<"k,time,phase,contact,x,y,z,facing,cx,cy,cz,yaw,pitch,roll,fov,boom,head,shoulder,legs,blink";
    for (const auto* n:Names)
        for(const auto* s : {".X",".Y",".Z",".W",".dX",".dY",".dZ"}) std::cout<<','<<n<<s;
    std::cout<<'\n';
    Controls c{};
    Attention focus;
    for(int k=0;k<=std::lround(end*hz);++k)
    {
        if(k)
        {
            c.forward=action=="guardian"||action=="firstlook"||action=="still"||action=="portrait"||action=="orbit"||action=="strafe"?0.:1.;
            c.right=action=="strafe"?1.:0.;
            c.sprint=action=="run" || action=="dash" || (action=="switch"&&k>hz*.65&&k<2.3*hz);
            c.toggle=(action=="firstlook"&&k==1) || (action=="switch"&&(k==std::lround(.4*hz)||k==std::lround(1.6*hz))) ||
                     ((action=="eyes"||action=="dash"||action=="strafe")&&k==1);
            c.mouseRight=(action=="orbit"||action=="portrait")?360./(.115*end*hz):0.;
            if (action=="eyes" || action=="dash" || action=="strafe")c.mouseUp=k>hz*.80 && k<hz*1.6?-75./(.115*.8*hz):0.;
            p.Advance(c,1./hz);
        }
        if (action=="guardian" && p.time>=4.2 && p.time<24.2 && visitor.Sample(p.time-4.2,motion))
            focus.Notice(motion[1].point(visitor.joints[1].pivot));
        focus.Update(p,k?1./hz:0.);
        Pose pose; pose.Sample(p,focus);
        std::cout<<k<<','<<p.time<<','<<p.phase<<','<<p.stepEvents;
        WriteVector(p.feet);std::cout<<','<<p.face;
        WriteVector(p.lens.eye);
        std::cout<<','<<p.lens.yaw<<','<<p.lens.pitch<<','<<p.lens.roll<<','<<p.lens.fov<<','<<p.lens.arm
                 <<','<<p.lens.headOpacity<<','<<p.lens.torsoOpacity<<','<<p.lens.legOpacity<<','<<pose.blink;
        for (const Skin& b:pose.bones)
        {
            WriteVector(b.q.xyz());std::cout<<','<<b.q.w;
            WriteVector(b.t);
        }
        std::cout<<'\n';
    }
    return 0;
}
