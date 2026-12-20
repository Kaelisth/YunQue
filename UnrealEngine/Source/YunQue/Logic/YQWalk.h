#pragma once
#include "YQSpatial.h"

namespace YQ
{
struct Controls
{
    double forward=0., right=0.;             // W-S, D-A
    double mouseRight=0., mouseUp=0.;        // raw relative counts per game frame
    double wheel=0.;
    bool sprint=false, toggle=false;
};
struct Tuning
{
    double lookDegrees=.115;
    double walkSpeed=215., sprintSpeed=635.;
    double motion=1.;            // scales only the small view offsets
    double viewTravel=.515;       // time to 99 percent settled
    bool reverseY=false;

    void Sanitize()
    {
        // Details-panel ranges do not constrain a manually edited INI.
        // Never let a single non-finite value poison persistent motion state.
        const Tuning defaults{};
        const auto limit=[](double x,double fallback,double lo,double hi)
        {
            return std::isfinite(x)?Bound(x,lo,hi):fallback;
        };
        lookDegrees=limit(lookDegrees,defaults.lookDegrees,.01,1.);
        walkSpeed=limit(walkSpeed,defaults.walkSpeed,100.,280.);
        sprintSpeed=limit(sprintSpeed,defaults.sprintSpeed,340.,750.);
        motion=limit(motion,defaults.motion,0.,1.5);
        viewTravel=limit(viewTravel,defaults.viewTravel,.31,.95);
    }
};
struct Lens
{
    V eye{}, pivot{};
    double yaw=0.,pitch=0.,roll=0.,fov=80.;
    double arm=0., headOpacity=1., torsoOpacity=1., legOpacity=1.;
    double weave=0.;
};
// Four first-order sections, integrated in closed form. V may reverse at any point,
// including a frame with zero travel. Position, velocity and acceleration stay continuous.
struct Dolly
{
    double a=0., b=0., c=0., x=0.;
    void reset(double n) {a=b=c=x=n;}
    void tune(double goal,double rate,double dt)
    {
        const double k=rate*dt,e=std::exp(-k);
        x=goal+e*((x-goal)+k*((c-goal)+.5*k*((b-goal)+k*(a-goal)/3.)));
        c=goal+e*((c-goal)+k*((b-goal)+.5*k*(a-goal)));
        b=goal+e*((b-goal)+k*(a-goal));
        a=goal+e*(a-goal);
        if (std::abs(x-goal)<1.e-9 && std::abs(c-goal)<1.e-9) reset(goal);
    }
};
struct Walker
{
    Tuning tune{};
    V feet=Hall::Spawn(), velocity{}, acceleration{};
    double time=0.,distance=0.,phase=.27;
    int contacts=0,contactSide=0;
    double contactWeight=0.;
    double speed=0.,moving=0.,running=0.;
    double desiredYaw=Hall::Facing(Hall::SpawnS);
    double desiredPitch=4.2*Radians;
    double yaw=desiredYaw,pitch=desiredPitch,face=desiredYaw;
    double yawRate=0.,turnRate=0.,localX=0.,localY=0.;
    bool first=false,reverseLead=false;
    Dolly mode{};
    Damped zoom{555.,0.};
    static constexpr double ViewBias=-7.339916214008862*Radians;
    static constexpr double PitchBias=3.290816*Radians;
    double initial=0., initialPhase=1.;
    bool openingHeld=false, openingFree=false;
    double zoomTarget=555.;
    Lens lens{};
    double arm=555.;
    double landing=0.;
    double shoulder=0.,spin=0.;
    Damped strideX{},strideY{},sideStepSize{},soleRoll{};
    double along=0.,across=0.;
    int stepEvents=0;

    void Place(double s=Hall::SpawnS, double r=Hall::SpawnR, double offset=0.)
    {
        tune.Sanitize();
        initial=0.;initialPhase=1.;openingHeld=openingFree=false;
        feet=Hall::Project(Hall::Place(s,r));
        desiredYaw=face=yaw=Wrap(Hall::Facing(Hall::Chainage(feet))+offset);
        velocity=acceleration={}; speed=0.; moving=0.; running=0.;
        yawRate=turnRate=localX=localY=shoulder=spin=along=across=0.;
        strideX.reset(0.);strideY.reset(0.);sideStepSize.reset(0.);soleRoll.reset(.5);reverseLead=false;
        arm=zoomTarget; zoom.reset(zoomTarget);
        mode.reset(first?1.:0.);
        UpdateLens(0.);
    }
    void FrameEntrance()
    {
        // This is a controllable third-person view. The first movement eases in from
        // the original long composition and a manual look takes priority immediately.
        if (first) return;
        tune.Sanitize();
        initial=1.;initialPhase=0.;openingHeld=true;openingFree=false;
        UpdateLens(0.);
    }
    double Blend() const {return Sat(mode.x);}
    static double ClipPitch(double v) {return Bound(v,-78.*Radians,78.*Radians);}
    void Advance(Controls in,double frameSeconds)
    {
        stepEvents=0;
        if (!std::isfinite(frameSeconds) || frameSeconds<0.) return;
        tune.Sanitize();
        // Keep discrete presses that arrive on a zero-time tick. In particular a
        // V at the opening is a manual takeover, even if time will advance later.
        if (in.toggle) first=!first;
        if (!std::isfinite(in.wheel)) in.wheel=0.;
        if (!std::isfinite(in.forward)) in.forward=0.;
        if (!std::isfinite(in.right)) in.right=0.;
        if (!std::isfinite(in.mouseRight)) in.mouseRight=0.;
        if (!std::isfinite(in.mouseUp)) in.mouseUp=0.;
        if (!first && in.wheel!=0.) zoomTarget=Bound(zoomTarget-52.*in.wheel,126.,692.);
        const V axes{Bound(in.forward,-1.,1.),Bound(in.right,-1.,1.)};
        const bool mouse=frameSeconds>0. && std::abs(in.mouseRight)+std::abs(in.mouseUp)>1.e-5;
        const bool aim=in.toggle || mouse;
        if (initial>0. && !openingFree && aim)
        {
            // Preserve the actual view bearing when the player takes over with the mouse or V.
            yaw=Wrap(yaw+ViewBias*initial);desiredYaw=Wrap(desiredYaw+ViewBias*initial);
            pitch=ClipPitch(pitch+PitchBias*initial);desiredPitch=ClipPitch(desiredPitch+PitchBias*initial);
            openingFree=true;
        }
        if (aim || (frameSeconds>0. && axes.sq()>.0001) || in.wheel!=0.) openingHeld=false;
        if (frameSeconds==0.) return;
        // Consume mouse travel once, not once for every simulation step. Clamp only pathological hitches.
        const double elapsed=Bound(frameSeconds,1.e-6,.2);
        const int count=static_cast<int>(std::ceil(elapsed*120.-1.e-10));
        const double dt=elapsed/count;
        const double gain=tune.lookDegrees*Radians/count;
        const double dx=Bound(in.mouseRight,-4096.,4096.)*gain;
        const double dy=Bound(in.mouseUp,-4096.,4096.)*gain*(tune.reverseY?-1.:1.);
        const V wish=axes.sq()>1.?axes.unit(X):axes;
        for (int sub=0;sub<count;++sub)
        {
            time+=dt;
            desiredYaw=Wrap(desiredYaw+dx);
            desiredPitch=ClipPitch(desiredPitch+dy);
            const double lastYaw=yaw;
            yaw=Wrap(yaw+Wrap(desiredYaw-yaw)*Fade(78.,dt));
            pitch=Mix(pitch,desiredPitch,Fade(78.,dt));
            yawRate=Mix(yawRate,Bound(Wrap(yaw-lastYaw)/dt,-9.,9.),Fade(12.,dt));
            if (!openingHeld && initial>0.)
            {
                initialPhase=Sat(initialPhase+dt/1.23);
                initial=1.-EaseInOut(initialPhase);
            }
            const double travelTime=tune.viewTravel*(1.+.37*initial);
            mode.tune(first?1.:0.,10.05/travelTime,dt);
            zoom.tune(zoomTarget,15.,dt);
            Move(wish,in.sprint,dt);
            UpdateLens(dt);
        }
    }
    void Move(V axes,bool fast,double dt)
    {
        const double s0=Hall::Chainage(feet),r0=Hall::Radial(feet);
        const V t=Hall::Forward(s0),n=Hall::Normal(s0);
        const double walk=tune.walkSpeed;
        const double run=tune.sprintSpeed;
        const V request=axes.yaw(yaw)*(fast?run:walk);
        double vt=request.dot(t),vn=request.dot(n);
        const double margin=Hall::BodyPad;
        // Brake only the inward component over the last few strides. A glancing
        // approach keeps its full tangential speed and never snags a section seam.
        const auto approach=[](double speedIn,double space)
        {
            if (space<.025) return 0.;
            const double limit=std::sqrt(2.*1610.*space);
            return Bound(speedIn,-limit,limit);
        };
        vn=approach(vn,vn<0.?r0-Hall::Inside-margin:Hall::Outside-margin-r0);
        vt=approach(vt,(vt<0.?s0-Hall::Lo(margin):Hall::Hi(margin)-s0)*r0/Hall::Radius);
        const V goal=t*vt+n*vn;
        const double accel=goal.sq()<1.?2700.:(goal.dot(velocity)<0.?3200.:(fast?1890.:1730.));
        const double brake=(goal.sq()+1.<velocity.sq())?2880.:accel;
        const V previous=velocity;
        const V eased=Towards(velocity,goal,brake*dt);
        const V travel=(eased+velocity)*(.5*dt);
        const double r1=Bound(r0+travel.dot(n),Hall::Inside+margin,Hall::Outside-margin);
        const double sampleRadius=(r0+r1)*.5;
        const double s1=Bound(s0+travel.dot(t)*Hall::Radius/sampleRadius,Hall::Lo(margin),Hall::Hi(margin));
        feet=Hall::Place(s1,r1);
        // Parallel transport of the view axes leaves orbit control untouched on a curved walk.
        const double drift=-(s1-s0)/Hall::Radius;
        desiredYaw=Wrap(desiredYaw+drift);
        yaw=Wrap(yaw+drift);
        face=Wrap(face+drift);
        const V t1=Hall::Forward(s1),n1=Hall::Normal(s1);
        double a=eased.dot(t),b=eased.dot(n);
        if ((s1<=Hall::Lo(margin)+.001 && a<0.) || (s1>=Hall::Hi(margin)-.001 && a>0.)) a=0.;
        if ((r1<=Hall::Inside+margin+.001 && b<0.) || (r1>=Hall::Outside-margin-.001 && b>0.)) b=0.;
        velocity=t1*a+n1*b;
        const double path=std::hypot((s1-s0)*sampleRadius/Hall::Radius,r1-r0);
        distance+=path;
        speed=velocity.len();
        acceleration=Mix(acceleration,(velocity-previous.yaw(drift))/dt,Fade(10.,dt));
        // In orbit mode only movement turns the body. Free look never spins an idle character.
        // Keep an orbit on the face until the dolly is near. Finish aligning
        // the shoulders under the lens while the coat is faded out.
        const double turnToView=Smooth(.51,.937,Blend());
        const double bearing=goal.sq()>9.?std::atan2(goal.y,goal.x):face;
        // In first person the view is independent of the legs. Turn the hips into
        // a sidestep so that the shoes can pass each other while holding their marks.
        // A backward diagonal is a backward step with the opposite shoulder leading.
        const V wishLocal=velocity.yaw(-yaw).unit(X);
        // Hold the leading shoulder across the sideways sector. Going from
        // S+D to D need not spin a sprinter 110 degrees underneath the camera.
        if (speed<1.) reverseLead=false;
        else if (std::abs(wishLocal.x)>.305) reverseLead=wishLocal.x<0.;
        const double lead=reverseLead?-1.:1.;
        // In the overlap of forward and backward motion, preserve the chosen
        // shoulder. Do not mirror the angle of the near-side hip at 90 degrees.
        const double slipAngle=.79*lead*std::atan2(wishLocal.y,wishLocal.x*lead);
        const double underView=Wrap(yaw+slipAngle*Smooth(3.,56.,speed));
        double target=Wrap(bearing+turnToView*Wrap(underView-bearing));
        if (turnToView>.999) target=underView;
        // Ease changes in body spin independently of the mouse. Resolve the tiny
        // ambiguity of an exact about-face by continuing the previous turn.
        double delta=Wrap(target-face);
        if (std::abs(delta)>Pi-.018 && spin*delta<0.) delta+=spin>0.?Turn:-Turn;
        Damped facing{0.,spin};
        facing.tune(delta,Mix(19.,20.,turnToView),dt);
        const double turnLimit=Mix(8.73,8.45,turnToView);
        spin=Bound(facing.v,-turnLimit,turnLimit);
        const double turn=Bound(facing.x,-dt*turnLimit,dt*turnLimit);
        face=Wrap(face+turn);
        const double neck=Wrap(yaw-face);
        const double twist=Bound(neck,-1.236,1.236)*Smooth(3.08,2.15,std::abs(neck));
        shoulder=Mix(shoulder,twist*Smooth(.756,.962,Blend()),Fade(34.,dt));
        turnRate=Mix(turnRate,Bound(turn/dt,-7.,7.),Fade(10.,dt));
        const double gait=Smooth(walk-.01,run-.01,speed);
        // A shallow approach to a barrier can leave any speed from rest to
        // a full sprint. Reduce step length once, not in both drive and direction.
        const double u=Sat(speed/std::min(176.,walk*.8));
        moving=Mix(moving,u*(1.5-.5*u*u),Fade(speed>20.?18.:16.,dt));
        running=Mix(running,gait,Fade(14.,dt));
        const V body=velocity.yaw(-face);
        const double divisor=std::max(speed,1.);
        strideX.tune(body.x/divisor,30.,dt);
        strideY.tune(body.y/divisor,30.,dt);
        localX=strideX.x;
        localY=strideY.x;
        // A sudden turn should not immediately move a planted foot from heel to toe.
        soleRoll.tune(Smooth(-.85,.85,localX),28.,dt);
        sideStepSize.tune(std::abs(localY),31.,dt);
        const V acc=acceleration.yaw(-face);
        along=Mix(along,Bound(acc.x/2070.,-1.,1.),Fade(11.,dt));
        across=Mix(across,Bound(acc.y/2070.,-1.,1.),Fade(11.,dt));
        const double stride=Stride()*std::max(moving,.0001);
        const int before=static_cast<int>(std::floor(phase*2.));
        phase+=std::min(path/stride,dt*2.32);
        const int after=static_cast<int>(std::floor(phase*2.));
        const int count=after-before;
        phase=UnitPhase(phase);
        landing*=std::exp(-dt*20.);
        if (count>0 && moving>.073 && speed>8.)
        {
            contacts+=count;
            // Phase zero is left heel contact, phase one half is right. A short
            // discarded step at a wall must not swap stereo sides thereafter.
            contactSide=after&1;
            stepEvents+=count;
            contactWeight=Mix(.48,1.,Smooth(walk*.25,run,speed))*Smooth(2.,42.,speed);
            landing=1.;
        }
    }
    int Footstep(int last) const
    {
        // The odd indices are the four right-foot recordings.
        const int take=(contacts*5+2*(contacts/5))%8;
        const int selected=(take&6)+contactSide;
        return selected==last?(selected+2)%8:selected;
    }
    double Stride() const
    {
        // Two footfalls. Both the planted foot and the cycle clock use the
        // filtered gait. Otherwise a tangential wall slide makes the shoe skate.
        return Mix(154.,363.,Sat(running));
    }
    void UpdateLens(double dt)
    {
        const double mix=Blend(),nearWeight=Smooth(.02,.98,mix);
        const double amount=tune.motion;
        const double cycle=Turn*phase;
        const double heave=(-std::cos(2.*cycle-.52)*.475-landing*.079)*moving;
        const double sideStep=std::sin(cycle+.017)*moving;
        const double sway=sideStep*amount;
        const double zBob=amount*(heave*Mix(.66,1.23,running)+.084*std::sin(time*1.76)*(1.-moving));
        const double tilt=(.037*std::sin(2.*cycle-.57)*moving-.072*along)*amount;
        const double entry=openingFree?0.:initial;
        const double camYaw=Wrap(yaw+entry*ViewBias);
        const double camPitch=ClipPitch(pitch+entry*PitchBias+Radians*tilt*Mix(.22,1.,mix));
        const V f=X.yaw(camYaw), right=Y.yaw(camYaw);
        const V back=-(f*std::cos(camPitch)+Z*std::sin(camPitch));
        const double longView=Smooth(116.,492.,zoom.x);
        // At the last two wheel positions frame the face, the brim and both shoulders.
        // Only a deliberate wheel gesture narrows this lens. A wall never changes FOV.
        const double portrait=Smooth(282.,126.,zoom.x);
        const double down=Smooth(0.,-52.*Radians,camPitch);
        const double up=Smooth(3.*Radians,53.*Radians,camPitch);
        const double focus=Mix(Mix(154.+7.8*portrait,210.,longView) - down*Mix(23.,77.,longView)+up*Mix(15.,6.,portrait),
                               489.291125253,initial);
        const double offset=Mix(Mix(-7.+5.2*portrait,-28.,longView),-75.80006548,initial);
        const double ride=running*moving;
        const V shoulders=feet + right*(offset+.62*sway)
                          + Z*(focus+zBob*1.4-ride*3.);
        // The near eye stays in front of the scarf. Only a small fraction of the pelvis cycle reaches it.
        const double lookDown=Smooth(-20.*Radians,-74.*Radians,camPitch);
        const V eyes=feet+Z*(168.4-ride*3.7+zBob)+right*(sway*.41)
                    + f*(14.6+ride*3.4+lookDown*3.8);
        V pivot=Hall::Project(Mix(shoulders,eyes,nearWeight),Hall::CameraPad+1.6);
        // Allow the close portrait to keep its horizontal clearance as
        // the camera dips under a brim. Stop extending before the optical
        // axis approaches vertical. The floor always wins at steep angles.
        const double minimum=(114.5+37.*ride)/std::max(.621,std::cos(camPitch));
        const double manual=zoom.x+ride*24.;
        const double backup=-SoftenMin(-manual,-minimum,9.);
        const double full=Mix(Mix(manual,backup,Smooth(8.*Radians,23.*Radians,camPitch)),
                              1275.558843951,initial);
        const double reach=Hall::PreferredReach(pivot,back,full);
        // Damping is independent of the strict geometric projection below. It is
        // safe to retain velocity through a fast orbit, including a mid-dolly V.
        if (dt<=0.) arm=reach;
        else arm=std::min(full,Mix(arm,reach,Fade(reach<arm?26.:12.,dt)));
        const double travel=arm*(1.-mix);
        const V requested=pivot+back*travel;
        V eye=Hall::SlideEye(requested,std::min(112.,.173*travel)*Smooth(0.,70.,travel));
        // Projecting the arm at a corner can remove most horizontal travel.
        // Resolve some of the vertical offset too, otherwise looking down
        // at a return leaves even the top of the hat below the frame.
        const double blocked=(eye-requested).dot(f);
        const double incline=std::sin(camPitch)/std::max(.52,std::cos(camPitch));
        eye.z+=.65*blocked*Smooth(0.,34.,blocked)*incline;
        // At the ends of the path a compressed arm can be shorter than the
        // shoulder offset. Bring the centre down to eye height without changing aim.
        const double stretched=(eye-pivot).len();
        const double direct=Smooth(224.,28.,stretched)*Smooth(135.,46.,arm);
        // When a wall shortens a long view, reframe progressively around
        // the upper chest. Keep the optical axis, FOV and raw aim unchanged.
        const double reframe=Smooth(410.,97.,stretched)*Smooth(.028,.495,1.-arm/full)*
                             Smooth(-52.*Radians,-19.*Radians,camPitch)*Smooth(68.*Radians,34.*Radians,camPitch);
        const double contact=1.-(1.-direct)*(1.-reframe);
        const double shoulderLine=eyes.z-7.4*reframe*Smooth(24.,98.,stretched);
        const double lift=contact*(shoulderLine-pivot.z);
        pivot.z+=lift;
        eye.z=Bound(eye.z+lift,28.95,1875.);
        const double length=(eye-pivot).len();
        const double toHat=(eye-(feet+Z*173.)).len();
        // Below the waist, distance to the chest alone can put the lens inside
        // a greave while looking sharply up. Cover the full vertical span and
        // widen the low part of the envelope for the trailing silk at speed.
        const double toBody=(eye-(feet+Z*Bound(eye.z,21.,141.))).len();
        const double low=Smooth(172.,107.,eye.z);
        const double protect=57.5+low*(21.8+7.*moving+30.*ride);
        lens.eye=eye; lens.pivot=pivot;
        lens.pitch=camPitch; lens.yaw=camYaw;
        lens.roll=Radians*Bound(amount*(.076*sideStep*mix-.087*across-.012*yawRate),-.19,.19);
        lens.fov=Mix(80.,86.,mix)+ride*Mix(4.35,3.68,mix)-(3.5*(1.-longView)+17.1*portrait)*(1.-mix);
        lens.fov=Mix(lens.fov,78.499107,initial*(1.-mix));
        lens.arm=length;
        // Keep the silhouette intact during the dolly. Only restore the first-person
        // sleeves, gauntlets, belt, skirt and boots once the lens is past the collar.
        const double silhouette=Smooth(54.,147.-41.*portrait+22.*reframe*(1.-portrait),toHat)*
                                Smooth(protect,protect+Mix(45.,30.,portrait),toBody)*
                                (1.-Smooth(.78,.965,mix));
        // Do not reveal the sleeves on an upward dolly until the eye has
        // risen past the shoulder plates. Looking down keeps the usual blend.
        const double risen=Smooth(4.3,.03,eyes.z-eye.z);
        const double inside=Smooth(.918,.997,mix)*(1.-Smooth(3.,26.,length))*risen;
        lens.headOpacity=silhouette;
        lens.torsoOpacity=silhouette;
        lens.legOpacity=Mix(silhouette,1.,inside);
        lens.weave=zBob;
    }
};
} // namespace YQ
