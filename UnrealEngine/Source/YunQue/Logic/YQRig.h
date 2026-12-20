#pragma once
#include "YQAttention.h"

namespace YQ
{
// Anatomical pivots are in the unposed mesh's centimetre space. Deformation deltas are
// intentionally independent of FBX bone roll and of any armature node inserted by import.
enum Joint : int
{
    Root, Hips, Spine, Chest, Head,
    ThighL, ShinL, FootL, ArmL, ForearmL, HandL, SkirtL,
    ThighR, ShinR, FootR, ArmR, ForearmR, HandR, SkirtR,
    Stream0, Stream1=Stream0+6, Stream2=Stream1+6, Stream3=Stream2+6,
    Tail=Stream3+6, LidL=Tail+4, LidR, GazeL, GazeR, JewelL, JewelR,
    Tassel, Mantle=Tassel+3, ApronL=Mantle+4, PlateL, TrainL, ApronR, PlateR, TrainR, Count
};
inline constexpr std::array<const char*,Count> Names{{
    "Root","Hips","Spine","Chest","Head",
    "Thigh_L","Shin_L","Foot_L","Arm_L","Bracer_L","Hand_L","Skirt_L",
    "Thigh_R","Shin_R","Foot_R","Arm_R","Bracer_R","Hand_R","Skirt_R",
    "Stream_0_0","Stream_0_1","Stream_0_2","Stream_0_3","Stream_0_4","Stream_0_5",
    "Stream_1_0","Stream_1_1","Stream_1_2","Stream_1_3","Stream_1_4","Stream_1_5",
    "Stream_2_0","Stream_2_1","Stream_2_2","Stream_2_3","Stream_2_4","Stream_2_5",
    "Stream_3_0","Stream_3_1","Stream_3_2","Stream_3_3","Stream_3_4","Stream_3_5",
    "Tail_0","Tail_1","Tail_2","Tail_3","Lid_L","Lid_R","Gaze_L","Gaze_R",
    "Jewel_L","Jewel_R","Tassel_0","Tassel_1","Tassel_2",
    "Mantle_0","Mantle_1","Mantle_2","Mantle_3",
    "Apron_L","Plate_L","Train_L","Apron_R","Plate_R","Train_R"
}};
inline constexpr std::array<V,4> Ribbons{{
    {-13.4,-6.1,110.1},{-14.2,9.1,110.2},{-12.6,-7.9,109.4},{-14.,8.4,109.2}
}};
inline constexpr std::array<double,4> RibbonLengths{{84.1,67.4,59.8,93.7}};
inline V Pivot(int bone)
{
    switch (bone)
    {
        case Hips: return {0.,0.,96.5};
        case Spine: return {0.,0.,108.3};
        case Chest: return {0.,0.,126.4};
        case Head: return {0.,0.,151.7};
        case LidL: case GazeL: return {8.36,-3.44,169.55};
        case LidR: case GazeR: return {8.36,3.44,169.55};
        case JewelL: return {-8.9,-14.1,98.6};
        case JewelR: return {-8.9,14.1,98.6};
        default: break;
    }
    if (bone>=ThighL && bone<=SkirtR)
    {
        const double s=bone<ThighR?-1.:1.;
        switch ((bone-ThighL)%7)
        {
            case 0: return {0.,10.1*s,96.5};
            case 1: return {0.,10.1*s,50.6};
            case 2: return {0.,10.1*s,8.8};
            case 3: return {0.,20.4*s,146.1};
            case 4: return {-1.8,23.5*s,117.2};
            case 5: return {4.5,25.6*s,91.7};
            case 6: return {-2.2,12.5*s,104.2};
        }
    }
    if (bone>=Stream0 && bone<Tail)
    {
        const int i=(bone-Stream0)/6;
        return Ribbons[i]-Z*(RibbonLengths[i]*((bone-Stream0)%6)/6.);
    }
    if (bone>=Tail && bone<LidL) return {-10.9,0.,173.-13.*(bone-Tail)};
    if (bone>=Tassel && bone<Mantle) return {-2.8,-17.8,178.5-5.*(bone-Tassel)};
    if (bone>=Mantle && bone<ApronL) return {-13.,0.,149.3-10.*(bone-Mantle)};
    if (bone>=ApronL && bone<Count)
    {
        const double sg=bone<ApronR?-1.:1.;
        switch ((bone-ApronL)%3)
        {
            case 0: return {11.6,sg*7.1,100.2};
            case 1: return {4.8,sg*14.9,100.2};
            case 2: return {-11.7,sg*7.1,100.2};
        }
    }
    return {};
}
struct Step
{
    V ankle{};
    Q angle{};
    double cycle=0.,swing=0.;
    double toe=0.,heel=0.;
};

inline double Blink(double t)
{
    const double beat=UnitPhase(t/17.36)*17.36;
    double result=0.;
    for (const double at : {2.75,6.09,6.44,10.43,15.21})
    {
        const double u=beat-at;
        result+=Smooth(-.073,.0,u)*(1.-Smooth(.025,.128,u));
    }
    return Sat(result);
}

struct Pose
{
    std::array<Skin,Count> bones{};
    std::array<Step,2> foot{};
    V hips{};
    double blink=0.;
    void follow(int joint,int parent,Q rotation)
    {
        const V source=Pivot(joint);
        bones[joint]=Skin::At(source,bones[parent].point(source),rotation);
    }
    static Step FootTarget(int side,const Walker& w,V dir,double gait,double drive)
    {
        Step f;
        const double sign=side==0?-1.:1.;
        const double p=UnitPhase(w.phase+.5*side);
        f.cycle=p;
        const double stride=w.Stride();
        const double lateral=w.sideStepSize.x;
        const double uphill=w.soleRoll.x;
        const double shift=Smooth(0.,.417,lateral);
        const double shorten=1.-.24*shift;
        const double ahead=Mix(36.9,31.8,gait)*shorten;
        const double behind=Mix(Mix(36.1,46.7,gait),Mix(44.8,55.2,gait),uphill)*shorten;
        const double stance=(ahead+behind)/stride;
        const double swing=Sat((p-stance)/(1.-stance));
        f.swing=swing;
        // A heel strike, flat loading and a distinct toe-off with the anchor under the forefoot.
        const double pass=Smooth(.55*stance,stance+.015,p);
        const double tiltAtStrike=Mix(-.211,-.117,gait);
        const double tiltAtPush=Mix(.677,1.109,gait);
        double rock=tiltAtStrike*(1.-Smooth(0.,stance*.24,p))+tiltAtPush*pass;
        rock=Mix(rock,tiltAtStrike,Smooth(.19,.85,swing));
        double strideAt=ahead-stride*p;
        if (p>=stance)
        {
            // A short catch and release keep both ends tangent to the planted phase. Early
            // flexion clears the floor, then the knee leads the ankle just before contact.
            const double s=swing, tangent=stride*(1.-stance);
            const double release=Mix(.128,.167,gait),catchup=Mix(.132,.105,gait);
            const double back=-behind-.5*tangent*release;
            const double front=ahead+.5*tangent*catchup;
            if (s<release) strideAt=-behind-tangent*s*(1.-s/(2.*release));
            else if (s>1.-catchup) strideAt=ahead+tangent*(1.-s)*(1.-(1.-s)/(2.*catchup));
            else strideAt=Mix(back,front,Smooth(release,1.-catchup,s));
        }
        // Sidesteps use a shorter ground contact. While a sole is planted it
        // must travel exactly as far back in local space as the root goes forward.
        const double halfWidth=Bound(7.28+lateral*behind,7.8,23.1);
        const double width=Mix(11.6,halfWidth,drive);
        const double contactTravel=strideAt*drive;
        double sideTravel=contactTravel*dir.y;
        sideTravel=-sign*SoftenMin(-sign*sideTravel,width-6.37,.8);
        const double lift=std::pow(Bound(std::sin(Pi*swing+.17*std::sin(Pi*swing)),0.,1.),Mix(1.31,1.43,gait))*
                          Mix(9.65,35.8,gait)*drive;
        // Heel-first forward, toe-first backward. Roll over the actual contact patch.
        const double progress=Smooth(.27*stance,.55*stance,p)*(1.-Smooth(.14,.83,swing));
        const double contact=Mix(-9.4,18.1,Mix(1.-progress,progress,uphill));
        rock*=drive*(1.-.26*lateral)*Mix(-.77,1.,uphill);
        const double toeOut=sign*Mix(.145,.05,drive)+.152*dir.y*drive;
        const Q yaw=RotZ(toeOut),q=yaw*RotY(rock);
        V center={Mix(-sign*3.8,0.,drive)+contactTravel*dir.x,sign*width+sideTravel,lift};
        const V offset=yaw*V{contact,0.,0.}+q*V{-contact,0.,8.8};
        f.ankle=center+offset;
        const double heel=(q*V{-9.4,0.,-8.72}).z;
        const double toe=(q*V{18.1,0.,-8.72}).z;
        const double lowest=heel<toe?heel:toe;
        f.ankle.z+=Bound(.065+lift-(f.ankle.z+lowest),0.,50.);
        f.heel=f.ankle.z+heel; f.toe=f.ankle.z+toe;
        // Carry the toe box inside the coping as a sprint comes to a stop. The
        // correction is horizontal and therefore leaves the heel/toe pivot grounded.
        const double radius=Hall::Radial(w.feet);
        // The sloped bronze footing extends beyond the carved rail. When
        // the boot clears its 11.9 cm crest, release that extra constraint.
        const double low=Smooth(22.,11.95,std::min(f.toe,f.heel));
        const double railGap=radius-Hall::Rail-Mix(17.6,Hall::CopingExtent,low);
        if (railGap<113.)
        {
            const V inward=Hall::Normal(Hall::Chainage(w.feet)).yaw(-w.face);
            const V n=q.conjugate()*inward;
            const double support=(n.x<0.?-20.6*n.x:10.6*n.x)+5.9*std::abs(n.y)+9.3*std::abs(n.z);
            const double limit=railGap-support-3.7;
            const double out=-f.ankle.dot(inward);
            f.ankle=f.ankle+inward*(out-SoftenMin(out,limit,5.));
        }
        f.angle=q;
        return f;
    }
    void Sample(const Walker& w,const Attention& watch={})
    {
        const double t=w.time,cycle=Turn*w.phase, breath=std::sin(1.76*t);
        const double drive=Sat(w.moving), gait=Sat(w.running), run=gait*drive;
        const double sine=std::sin(cycle),cosine=std::cos(cycle);
        const double lean=Bound(w.turnRate/6.,-1.,1.);
        const double gust=.64*std::sin(.876*t+.13)+.36*std::sin(2.36*t);
        // A direction filter crosses zero when the player reverses. Preserve
        // its magnitude here, so feet pass through centre instead of teleporting.
        const V travel={w.localX,w.localY};
        bones[Root]={};
        foot[0]=FootTarget(0,w,travel,gait,drive);
        foot[1]=FootTarget(1,w,travel,gait,drive);
        const double hipRide=Mix(-2.35*std::cos(2.*cycle+.16),-4.2*std::cos(2.*cycle-1.38),gait);
        const double drop=Mix(94.36,92.96,drive)-3.61*run;
        hips={.67+2.2*run,-2.75*drive*std::sin(cycle-.28)+.64*std::sin(t*.88)*(1.-drive),
              drop+hipRide*drive+.28*breath*(1.-drive)};
        Q lower=RotZ(-.108*drive*cosine)*RotX(-.031*drive*sine+.014*breath);
        // Lower the pelvis by the minimum amount necessary to keep both legs in reach.
        for (int i=0;i<2;++i)
        {
            const V origin=lower*(Pivot(ThighL+i*7)-Pivot(Hips));
            // During cross-steps the free ankle can outrun the leg. Constrain its planar
            // reach before solving the knee. Keep heel height and the free swing arc unchanged.
            const V desired=foot[i].ankle-(hips+origin);
            const double pelvisFloor=Mix(Mix(88.2,85.5,run),hips.z,.925);
            const double dz=pelvisFloor+origin.z-foot[i].ankle.z;
            const double allowed=std::sqrt(Bound(87.56*87.56-dz*dz,1.,87.56*87.56));
            const double length=desired.flat().len();
            const double softened=SoftenMin(length,allowed,4.2);
            if (length>softened && length>.01)
                foot[i].ankle=foot[i].ankle+desired.flat()*(softened/length-1.);
            const V d=foot[i].ankle-(hips+origin);
            const double horizontal=d.flat().sq();
            const double span=87.58*87.58-horizontal;
            const double limit=foot[i].ankle.z+std::sqrt(span>.01?span:.01)-origin.z;
            if (hips.z>limit) hips.z=limit;
        }
        hips.z=Bound(hips.z,75.,97.);
        bones[Hips]=Skin::At(Pivot(Hips),hips,lower);
        const double tilt=.029+.035*drive+.135*run+.051*w.along;
        const double bank=-.08*run*lean-.026*w.across;
        Q torso=RotZ(.078*drive*std::cos(cycle-.21)+.023*lean)*RotY(tilt*.64)*RotX(bank);
        follow(Spine,Hips,torso);
        // The shoulder girdle counter-rotates to keep the arms aligned with the first-person camera.
        const double counterTurn=w.shoulder;
        Q chest=RotZ(counterTurn+.134*drive*std::cos(cycle-.19)+.043*lean+.015*std::sin(t*.75))*
                RotY(tilt-.011*breath)*RotX(bank+.037*drive*std::sin(cycle-.63));
        follow(Chest,Spine,chest);
        const double glance=Bound(1.04*std::sin(w.yaw-w.face),-.72,.72);
        const double freeLook=1.-.91*Sat(watch.interest.x);
        const double look=watch.neckSide.x+freeLook*(glance*drive*.35+.073*(1.-drive)*std::sin(t*.83)+.049*lean);
        const double nod=Bound(freeLook*(.03-.23*w.pitch+.018*std::cos(t*1.47)+drive*.017*std::sin(2.*cycle))
                               -watch.neckUp.x,-.174,.265);
        Q head=RotZ(look)*RotY(nod)*RotX(bank*.25+.013*std::cos(t*1.25));
        follow(Head,Chest,head);
        blink=Blink(t);
        const double glanceFine=Bound(watch.irisSide.x+freeLook*(.048*std::sin(t*.61)+.026*std::sin(t*1.99)
                                        +.041*lean),-.126,.126);
        const double glanceDown=Bound(freeLook*(.033*std::sin(t*1.52)-w.pitch*.028)-watch.irisUp.x,-.073,.073);
        for (int i=0;i<2;++i)
        {
            const int slot=ThighL+i*7;
            const double sg=i?1.:-1.;
            const V start=bones[Hips].point(Pivot(slot)),target=foot[i].ankle;
            const V n=(target-start).unit(-Z);
            const V pole={1.,sg*.155+.185*travel.y*drive,0.};
            const V kneeDirection=(pole-n*pole.dot(n)).unit(X);
            const double dist=Bound((target-start).len(),5.,87.69);
            constexpr double thigh=45.9,shin=41.8;
            const double a=(thigh*thigh-shin*shin+dist*dist)/(2.*dist);
            const double b=std::sqrt(Bound(thigh*thigh-a*a,0.,thigh*thigh));
            const V knee=start+n*a+kneeDirection*b;
            bones[slot]=Skin::At(Pivot(slot),start,Q::Between(-Z,knee-start)*RotZ(.053*sg));
            bones[slot+1]=Skin::At(Pivot(slot+1),knee,Q::Between(-Z,target-knee)*RotZ(.062*sg));
            bones[slot+2]=Skin::At(Pivot(slot+2),target,foot[i].angle);
            // Left arm counter-swings when the right heel leads. Elbows flex through the run.
            const double swing=sg*std::cos(cycle+Mix(.24,1.03,gait))*drive*Mix(.454,1.014,gait)*travel.x;
            const double spread=.113+.066*drive+.047*run;
            const Q arm=RotZ(counterTurn)*RotX(sg*spread)*RotY(-swing+.062+run*.308-.018*breath);
            const Q fore=RotZ(counterTurn)*RotX(sg*spread*.61)*RotZ(-sg*(.19+.195*run))*
                         RotY(-swing*.90-.107-run*.887-.03*breath);
            follow(slot+3,Chest,arm);
            follow(slot+4,slot+3,fore);
            follow(slot+5,slot+4,fore*RotX(-sg*.104)*RotY(-.031+.033*breath));
            // A hinged front, flank, side and train leave room for each knee to lift on its own.
            const double thighAngle=std::atan2(knee.x-start.x,start.z-knee.z);
            const double lift=Bound(thighAngle,0.,1.56);
            const double trail=Bound(-thighAngle,0.,1.);
            const double sideLift=Bound((knee.y-start.y)*sg/38.,0.,.88);
            const double flare=.041+.077*drive+.073*run+sideLift*.87;
            const double ripple=.036*std::sin(t*2.65+.39*sg)-.065*drive*sg*std::cos(cycle-.44);
            const int panel=ApronL+3*i;
            follow(slot+6,Hips,RotX(sg*(flare+.029))*
                   RotY(.062+.202*run-.448*lift+.706*trail+ripple)*RotZ(.075*sg));
            follow(panel,Hips,RotX(sg*(flare*.53+.033))*RotY(.018-1.061*lift+.41*trail+ripple*.31)*
                   RotZ(-.035*sg));
            follow(panel+1,Hips,RotX(sg*(flare+.059))*RotY(.018-.893*lift+.579*trail+ripple*.53)*
                   RotZ(-.042*sg));
            follow(panel+2,Hips,RotX(sg*(flare*.55+.044))*
                   RotY(.117+.317*run+.945*trail+ripple)*RotZ(.041*sg));
            const V hinge=V{-sg*std::sin(.27),std::cos(.27),0.};
            follow(LidL+i,Head,head*Q::Axis(hinge,blink*.465));
            follow(GazeL+i,Head,head*RotZ(glanceFine)*RotY(glanceDown));
            // Let the lid occlude the iris. A 0.26 mm recess buries the glints without crossing the sclera.
            bones[GazeL+i].t=bones[GazeL+i].t+head*V{-.025,-sg*.0069,0.}*Smooth(.055,.425,blink);
            follow(JewelL+i,Hips,RotY(.09+.415*run+.132*drive*sg*std::sin(cycle-.52))*
                   RotX(sg*(.064+.043*std::sin(t*2.3+sg))-.17*lean));
        }
        // The capsule only protects the torso. Constrain the four flowing ribbons
        // separately, preserving link lengths instead of scaling the whole costume.
        const double radius=Hall::Radial(w.feet);
        const double innerSpace=radius-Hall::Rail-17.6;
        const double outerSpace=Hall::Radius-483.6-radius;
        const bool byRail=innerSpace<=outerSpace;
        const double gap=byRail?innerSpace:outerSpace;
        const double s=Hall::Chainage(w.feet);
        const V inward=Hall::Normal(s).yaw(-w.face)*(byRail?1.:-1.);
        // The arc exceeds 180 degrees. Only test the nearby return, otherwise
        // the infinite plane of a distant gate could reach back across the ring.
        const bool start=s<Hall::Start+192.;
        const bool atGate=start || s>Hall::End-192.;
        const V endNormal=atGate?Hall::Forward(start?Hall::Start:Hall::End)*(start?1.:-1.):V{};
        const V along=endNormal.yaw(-w.face);
        const double endGap=atGate?(w.feet-Hall::Center()).dot(endNormal)-Hall::ReturnExtent:1.e6;
        for (int j=0;j<4;++j)
        {
            const int bone=Stream0+j*6;
            const double dir=j%2?1.:-1.;
            for (int k=0;k<6;++k)
            {
                const double u=k/5.;
                const double ripple=std::sin(t*4.14-k*1.013+j*1.73)*(.059+.209*u);
                const double trail=.31+.165*drive+.571*run+ripple+.086*gust+.102*u;
                const double side=dir*(.11+.133*u)+(.096+.112*u)*std::sin(t*2.247-.83*k+.66*j)
                                -.122*gust-.235*lean-.198*travel.y*drive;
                const double twist=.317*std::sin(t*2.62-.544*k+j);
                const int parent=k==0?int(Hips):bone+k-1;
                Q flow=RotX(side)*RotY(trail)*RotZ(twist);
                if (gap<136. || atGate)
                {
                    const V pivot=bones[parent].point(Pivot(bone+k));
                    const double link=RibbonLengths[j]/6.;
                    // Bend at the pivot, never scale the link. Restore the
                    // downward component after removing outward travel so
                    // the second wall cannot undo the first in a corner.
                    auto curve=[&](V normal,double available)
                    {
                        const V d=flow*(-Z);
                        const double room=available+pivot.dot(normal);
                        const double rate=d.dot(normal);
                        const double maxOut=Bound((room-13.2)/(link+13.),-.95,1.22);
                        const double legal=-SoftenMin(-rate,maxOut,.21);
                        if (legal>rate+1.e-8)
                        {
                            const V horizontal=d.flat()+normal*(legal-rate);
                            const V bent=(horizontal-Z*std::sqrt(std::max(0.,1.-horizontal.sq()))).unit(-Z);
                            flow=Q::Between(d,bent)*flow;
                        }
                    };
                    if (gap<136.) curve(inward,gap);
                    if (atGate) curve(along,endGap);
                }
                follow(bone+k,parent,flow);
            }
        }
        for (int i=0;i<4;++i)
        {
            const double bend=.335+.144*drive+.285*run+.061*std::sin(t*3.12-.87*i);
            const double crosswind=-.118*std::sin(t*2.28-.54*i)-.306*lean+.21*gust;
            follow(Tail+i,i==0?int(Head):Tail+i-1,
                   RotX(crosswind)*RotY(bend)*RotZ(.09*std::sin(t*3.8-i*.91)+(.61-.135*i)*watch.neckSide.x));
            follow(Mantle+i,i==0?int(Chest):Mantle+i-1,
                   RotY(.166+run*.39+(.025+.038*i)*std::cos(t*3.29-.65*i))*
                   RotX(.025*i*gust-lean*.093)*RotZ(.023*i*std::sin(t*2.4-.74*i)));
        }
        for (int i=0;i<3;++i)
        {
            const double twist=.105*std::sin(3.141*t-.54*i)+.062*std::cos(8.*t-.77*i);
            follow(Tassel+i,i==0?int(Head):Tassel+i-1,
                   RotX(-.145-.051*gust-.11*lean)*RotY(.083+.418*run+.166*drive+twist));
        }
    }
};
} // namespace YQ
