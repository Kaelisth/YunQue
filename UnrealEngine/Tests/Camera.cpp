// Deliberately graze each wall, including the two places at which a ray cast
// would cross a corner. This test runs against the camera code compiled into the game.
#include "../Source/YunQue/Logic/YQWalk.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using namespace YQ;

namespace
{
unsigned long long samples=0, segments=0;
unsigned errors=0;
double peakArc=0., peakQuotient=0., lowEye=1.e5, peakJump=0.;
void demand(bool test, const char* what)
{
    if (test) return;
    if (++errors<=10) std::fprintf(stderr,"Frame %llu: %s\n",samples,what);
}

void validate(const Walker& w)
{
    ++samples;
    const Lens& v=w.lens;
    demand(Hall::Contains(w.feet,Hall::BodyPad),"character outside");
    for(int j=0;j<=8;++j)
    {
        const V p=Mix(v.pivot,v.eye,j*.125);
        demand(Hall::Contains(p,Hall::CameraPad),"sightline outside");
        demand(p.z>28.8,"clipped through floor");
        ++segments;
    }
    lowEye=std::min(lowEye,v.eye.z);
    demand(v.arm>=0. && v.arm<=(w.initial>0.?1276.:717.),"arm length");
    demand(std::abs((v.eye-v.pivot).len()-v.arm)<1.e-5,"arm measurement");
    demand(v.headOpacity>=0. && v.headOpacity<=1. &&
        v.torsoOpacity>=0. && v.torsoOpacity<=1. && v.legOpacity>=0. && v.legOpacity<=1.000001,"opacity");
    demand(v.fov>59.2 && v.fov<91.,"zoom angle");
    demand(std::isfinite(v.yaw) && std::abs(v.pitch)<79.*Radians && std::abs(v.roll)<.2*Radians,"rotation");
    demand(std::abs(v.weave)<=1.03,"bob");
    // At high upward angles the boom is low enough to touch the shins.
    // The armour should already have dissolved before entering their volume.
    if ((v.eye-w.feet).flat().len()<55. && v.eye.z<142.)
        demand(v.headOpacity==0. && v.torsoOpacity==0. && v.legOpacity==0.,"low angle inside armour");
    if (v.legOpacity>.06 && v.headOpacity<.0001)
        demand(v.eye.z>159.5,"sleeves restored too early");
    if (w.Blend()>.99999)
    {
        demand(v.headOpacity==0. && v.torsoOpacity==0. && v.legOpacity>.99,"first person masks");
        demand(v.eye.z>163. && v.eye.z<170.,"first person eye height");
    }
}

void orbit(double s,double r,int hz,int deg,double zoom,double tilt)
{
    Walker w;w.zoomTarget=zoom;w.desiredPitch=w.pitch=tilt*Radians;w.Place(s,r);
    const V position=w.feet;
    const double facing=w.face;
    const double da=double(deg)/hz;
    Controls c; c.mouseRight=da/w.tune.lookDegrees;
    const int frames=360*hz/std::abs(deg);
    double peak=0.;
    for(int k=0;k<frames+hz/2;++k)
    {
        const Lens before=w.lens;
        w.Advance(k<frames?c:Controls{},1./hz);
        const double step=(w.lens.eye-before.eye).len();
        validate(w);
        peak=std::max(peak,step);
        demand(std::abs(before.fov-w.lens.fov)<1.e-8,"wall altered field of view");
        demand((w.feet-position).len()<.00001 && std::abs(Wrap(w.face-facing))<.00001,"idle orbit moved the body");
    }
    const double ratio=peak/(std::abs(da)*Radians*zoom);
    peakQuotient=std::max(peakQuotient,ratio);
    // A wall may compress the arm faster than a free arc, but not snap it across the actor.
    demand(ratio<3.6,"abrupt wall contact");
    demand(std::abs(Wrap(w.yaw-facing))<.00001,"full turn lost raw mouse movement");
    if (hz==60 && std::abs(deg)==90 && zoom==555. && tilt==4.2)
    {
        peakArc=std::max(peakArc,peak);
        demand(peak<24.,"tangential step exceeds 24 cm");
    }
}

void change(double s,double r,int hz,int bearing,double tilt)
{
    Walker w;
    w.desiredPitch=w.pitch=tilt*Radians;
    w.Place(s,r,bearing*Radians);
    const double oldYaw=w.lens.yaw;
    const double oldPitch=w.lens.pitch;
    const V initial=w.lens.eye;
    const int frames=hz*2;
    for (int k=0;k<frames*2;++k)
    {
        Controls c;
        c.toggle=k==0 || k==frames;
        const Lens old=w.lens;
        w.Advance(c,1./hz);
        validate(w);
        const double jump=(w.lens.eye-old.eye).len()*hz;
        peakJump=std::max(peakJump,jump);
        demand(jump<3700.,"staccato V transition");
        demand(std::abs(Wrap(w.lens.yaw-oldYaw))<1.e-5 &&
               std::abs(w.lens.pitch-oldPitch)<1.e-5,"V changed look direction");
        if(k==frames-1)
        {
            demand(w.first && w.lens.arm<.005,"first person did not settle");
            demand((w.lens.eye-w.feet).flat().len()<19.,"first person not at body");
        }
    }
    demand(!w.first && (w.lens.eye-initial).len()<.3,"round trip did not restore view");
}

void portrait()
{
    for(int hz: {24,30,60,90,120,144,165,240})
    {
        Walker w; w.Place();
        const V feet=w.feet;
        for(int k=0;k<4*hz;++k)
        {
            Controls c;
            c.wheel=k<12?1.:0.;
            c.mouseRight=180./(w.tune.lookDegrees*hz);
            w.Advance(c,1./hz);
            validate(w);
            if (k>2*hz)
            {
                demand(w.lens.arm>125.9 && w.lens.arm<126.1,"close position");
                demand(w.lens.fov<60. && w.lens.fov>59.2,"close portrait");
                demand(w.lens.headOpacity>.9999 && w.lens.legOpacity>.9999,"unwanted portrait fade");
            }
        }
        demand((feet-w.feet).len()<1.e-5,"portrait translated character");
        w.tune.motion=0.;
        for(int k=0;k<3*hz;++k)
        {
            Controls c; c.sprint=true; c.forward=1.;
            c.mouseRight=.65; c.toggle=k==0 || k==hz || k==hz+3;
            w.Advance(c,1./hz);validate(w);
            demand(w.lens.weave==0. && w.lens.roll==0.,"motion reduction ignored");
        }
    }
}
// Off-axis compression can leave a mathematically legal eye looking
// past the character. Project two upper-body anchors into a 16:9 frustum.
double ScreenExtent(const Lens& view,V point)
{
    const V p=RotX(view.roll)*(RotY(view.pitch)*(point-view.eye).yaw(-view.yaw));
    const double halfWidth=p.x*std::tan(.5*view.fov*Radians);
    return halfWidth>1.e-4?std::max(std::abs(p.y),std::abs(p.z)*16./9.)/halfWidth:1.e6;
}
void composition()
{
    for(double zoom : {555.,692.})
    {
        unsigned frames=0,visible=0;
        double head=0.,chest=0.;
        for(int site=0;site<9;++site)
        for(int tilt=-78;tilt<=78;tilt+=6)
        for(double gap : {0.,62.,138.,239.})
        for(double turn : {-1.,1.})
        {
            Walker w;
            w.zoomTarget=zoom;
            w.pitch=w.desiredPitch=tilt*Radians;
            const double pad=Hall::BodyPad+gap;
            w.Place(site<3?Hall::SpawnS:site<6?Hall::Lo(pad):Hall::Hi(pad),
                    site%3==1?Hall::Outside-pad:site%3==0?Hall::Inside+pad:Hall::SpawnR);
            Controls key;
            key.mouseRight=turn*1.5/w.tune.lookDegrees;
            for(int i=-45;i<240;++i)
            {
                w.Advance(key,1./60.);
                if(i<0)continue;
                validate(w);
                ++frames;
                if(w.lens.headOpacity<.5)continue;
                ++visible;
                head=std::max(head,ScreenExtent(w.lens,w.feet+Z*169.7));
                chest=std::max(chest,ScreenExtent(w.lens,w.feet+Z*122.));
            }
        }
        demand(visible>.80*frames,"excessive fading during a third-person orbit");
        demand(head<.92 && chest<.97,"visible head or chest slipped out of frame");
        std::printf("Framing %.0f cm, %u of %u frames at least half visible. Peak head %.4f, chest %.4f (edge 1)\n",
                    zoom,visible,frames,head,chest);
    }
    Walker close;
    close.zoomTarget=126.;
    close.pitch=close.desiredPitch=45.*Radians;
    close.Place(Hall::SpawnS,Hall::SpawnR,Pi);
    demand(close.lens.headOpacity>.999 && close.lens.legOpacity>.999,"ghosting on a low-angle portrait");
}

void stress()
{
    for(int hz:{24,30,60,90,120,144,165,240})
    {
        Walker w;w.Place();w.FrameEntrance();
        for (int i=0;i<7*hz;++i)
        {
            Controls c;
            c.toggle=(i%13==0 || i%23==0);
            c.wheel=(i%7==0?1.:i%11==0?-1.:0.);
            c.mouseRight=(i%43==1?1510.:0.)-38.;
            c.mouseUp=(i/36)%2==0?49.:-49.;
            c.right=(i/hz)%2==0?-1.:1.;
            c.forward=1.;c.sprint=true;
            w.Advance(c,i%71==63?.64:1./hz); validate(w);
        }
    }
}
}
int main()
{
    for (int site=0;site<9;++site)
    {
        const double r=site/3==0?Hall::Inside+Hall::BodyPad:site/3==1?Hall::Outside-Hall::BodyPad:Hall::SpawnR;
        const double s=site%3==0?Hall::Lo(Hall::BodyPad):site%3==1?Hall::Hi(Hall::BodyPad):Hall::SpawnS;
        for(int hz:{24,30,60,90,120,144,165,240})
        {
            for(int spin:{-360,-180,-90,90,180,360})
            {
                orbit(s,r,hz,spin,555.,4.2);
                orbit(s,r,hz,spin,126.,-32.);
                orbit(s,r,hz,spin,692.,34.);
            }
            for(int heading:{-180,-125,-90,-35,0,45,90,130})
                for(double tilt:{-78.,4.2,78.}) change(s,r,hz,heading,tilt);
        }
    }
    portrait(); composition(); stress();
    std::printf("Camera frames %llu, interior segment samples %llu, 9 sites, 24-240 Hz\n",samples,segments);
    std::printf("Max eye delta at 60 Hz / 90 deg/s / 555 cm = %.3f cm, max arc multiple %.3f\n",peakArc,peakQuotient);
    std::printf("Min floor clearance %.4f cm, peak dolly speed %.1f cm/s\n",lowEye,peakJump);
    std::printf("Failed assertions %u\n",errors);
    return errors?EXIT_FAILURE:EXIT_SUCCESS;
}

