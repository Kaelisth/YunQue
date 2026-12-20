// Copyright 2026 YunQue project contributors.
// Centimetres, radians, X forward, Y right, Z up. Shared between the game and standalone tests.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace YQ
{
inline constexpr double Pi = 3.14159265358979323846;
inline constexpr double Turn = 2.0 * Pi;
inline constexpr double Radians = Pi / 180.0;
inline constexpr double Degrees = 180.0 / Pi;

inline double Bound(double v, double lo, double hi) {return v < lo ? lo : (v > hi ? hi : v);}
inline double Sat(double v) {return Bound(v, 0., 1.);}
inline double Mix(double a, double b, double t) {return a + (b-a)*t;}
inline double Smooth(double a, double b, double x)
{
    const double t = Sat((x-a)/(b-a));
    return t*t*(3.-2.*t);
}
inline double EaseInOut(double t) {t=Sat(t); return t*t*t*(10.+t*(6.*t-15.));}
inline double Wrap(double a) {return std::remainder(a,Turn);}
inline double UnitPhase(double f) {return f-std::floor(f);}
inline double Fade(double rate, double dt) {return 1.-std::exp(-dt*rate);}
inline double SoftenMin(double a, double b, double width)
{
    const double s = Sat(1.-std::abs(a-b)/width);
    return (a<b?a:b)-.25*width*s*s;
}
struct V
{
    double x=0.,y=0.,z=0.;
    constexpr V()=default;
    constexpr V(double x0,double y0,double z0=0.) : x(x0),y(y0),z(z0) {}
    V operator + (V v) const {return {x+v.x,y+v.y,z+v.z};}
    V operator - (V v) const {return {x-v.x,y-v.y,z-v.z};}
    V operator - () const {return {-x,-y,-z};}
    V operator * (double s) const {return {x*s,y*s,z*s};}
    V operator / (double s) const {return {x/s,y/s,z/s};}
    double dot(V v) const {return x*v.x+y*v.y+z*v.z;}
    V cross(V v) const {return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
    double sq() const {return dot(*this);}
    double len() const {return std::sqrt(sq());}
    V flat() const {return {x,y,0.};}
    V unit(V fallback) const {const double n=len(); return n>1.e-9? *this/n : fallback;}
    V yaw(double a) const
    {
        const double c=std::cos(a),s=std::sin(a);
        return {x*c-y*s,x*s+y*c,z};
    }
    bool finite() const {return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
};
inline constexpr V X{1.,0.,0.},Y{0.,1.,0.},Z{0.,0.,1.};
inline V Mix(V a,V b,double t) {return a+(b-a)*t;}
inline V Towards(V a,V b,double maxStep)
{
    const V d=b-a;
    const double n=d.len();
    return n<=maxStep || n<1.e-9 ? b : a+d*(maxStep/n);
}
// A rotation acts on its right. Quaternion fields match FQuat.
struct Q
{
    double x=0.,y=0.,z=0.,w=1.;
    constexpr Q()=default;
    constexpr Q(double x0,double y0,double z0,double w0) : x(x0),y(y0),z(z0),w(w0) {}
    V xyz() const {return {x,y,z};}
    double dot(Q q) const {return x*q.x+y*q.y+z*q.z+w*q.w;}
    Q operator - () const {return {-x,-y,-z,-w};}
    Q conjugate() const {return {-x,-y,-z,w};}
    Q unit() const
    {
        const double n=std::sqrt(dot(*this));
        return n>1.e-10 ? Q{x/n,y/n,z/n,w/n} : Q{};
    }
    Q operator * (Q b) const
    {
        const V v=b.xyz()*w + xyz()*b.w + xyz().cross(b.xyz());
        return {v.x,v.y,v.z,w*b.w-xyz().dot(b.xyz())};
    }
    V operator * (V v) const
    {
        const V t=xyz().cross(v)*2.;
        return v+t*w+xyz().cross(t);
    }
    static Q Axis(V n,double angle)
    {
        const double k=std::sin(angle*.5);
        return {k*n.x,k*n.y,k*n.z,std::cos(angle*.5)};
    }
    static Q Between(V from,V to)
    {
        const V a=from.unit(X),b=to.unit(X);
        const double d=a.dot(b);
        if (d<-.999999) return Axis(a.cross(std::abs(a.z)<.9?Z:X).unit(Y),Pi);
        const V k=a.cross(b);
        return Q{k.x,k.y,k.z,1.+d}.unit();
    }
};
inline Q Mix(Q a,Q b,double t)
{
    if (a.dot(b)<0.) b=-b;
    return Q{Mix(a.x,b.x,t),Mix(a.y,b.y,t),Mix(a.z,b.z,t),Mix(a.w,b.w,t)}.unit();
}
inline Q RotX(double v) {return Q::Axis(X,v);}
inline Q RotY(double v) {return Q::Axis(Y,v);}
inline Q RotZ(double v) {return Q::Axis(Z,v);}
struct Skin
{
    Q q{};
    V t{};
    V point(V p) const {return q*p+t;}
    static Skin At(V pivot,V destination,Q delta)
    {
        delta=delta.unit();
        return {delta,destination-delta*pivot};
    }
};
struct Damped
{
    double x=0.,v=0.;
    void reset(double value) {x=value; v=0.;}
    // Analytic critically damped response. Do not discard velocity when V is pressed twice.
    void tune(double goal,double omega,double seconds)
    {
        const double e=std::exp(-seconds*omega);
        const double d=x-goal, k=v+omega*d;
        x=goal+(d+seconds*k)*e;
        v=(v-seconds*omega*k)*e;
        if (std::abs(x-goal)<1.e-6 && std::abs(v)<1.e-5) reset(goal);
    }
};

// Centre line of the column row. Travel s increases in the direction of the opening shot.
// Unwrapped [start,end] lies inside (-pi,+pi). The gallery spans more than half a circle.
struct Hall
{
    static constexpr double Radius=175000.;
    static constexpr double Bay=17780.;
    static constexpr double Span=Bay*.25;
    static constexpr int Bays=36;
    static constexpr double Origin=4550.;
    static constexpr double Start=Origin-12.*Bay;
    static constexpr double End=Origin+24.*Bay;
    static constexpr double Rail=Radius-2252.;
    static constexpr double Inside=Radius-2224.; // 10.5 cm inside the broadest stone post
    static constexpr double Outside=Radius-515.; // 31.4 cm before the nearest lotus plinth
    static constexpr double Gate=70.;             // short transverse bronze finials at both ends
    static constexpr double BodyRadius=39.;
    // The support volume has to cover a swinging gauntlet as well as
    // the collision capsule. Stone-to-stone width and the lens path are unchanged.
    static constexpr double BodyPad=BodyRadius+21.;
    static constexpr double CopingExtent=44.1;
    static constexpr double ReturnExtent=45.8;
    static constexpr double CameraPad=14.;
    static constexpr double SpawnS=1276.5;
    static constexpr double SpawnR=Radius-1804.;
    static constexpr int WallSlices=Bays*16;
    static constexpr double WallStep=(End-Start)/WallSlices;
    static V Center() {return {-Radius,0.,0.};}
    static V Normal(double s) {return {std::cos(s/Radius),-std::sin(s/Radius)};}
    static V Forward(double s) {const V n=Normal(s); return {n.y,-n.x};}
    static double Facing(double s) {return -Pi*.5-s/Radius;}
    static V Place(double s,double r,double z=0.) {return Center()+Normal(s)*r+Z*z;}
    static V Spawn() {return Place(SpawnS,SpawnR);}
    static double Chainage(V p) {return Radius*std::atan2(-p.y,p.x+Radius);}
    static double Radial(V p) {return (p-Center()).flat().len();}
    static double Lo(double pad) {return Start+Gate+pad*Radius/Inside;}
    static double Hi(double pad) {return End-Gate-pad*Radius/Inside;}
    static bool Contains(V p,double pad=0.,double tolerance=1.e-5)
    {
        const double s=Chainage(p),r=Radial(p);
        return p.finite() && s>=Lo(pad)-tolerance && s<=Hi(pad)+tolerance &&
            r>=Inside+pad-tolerance && r<=Outside-pad+tolerance;
    }
    static V Project(V p,double pad=BodyPad)
    {
        if (!p.finite() || Radial(p)<1.) return Spawn();
        return Place(Bound(Chainage(p),Lo(pad),Hi(pad)),Bound(Radial(p),Inside+pad,Outside-pad),p.z);
    }
    // Orbit close to a wall. A line cast alone becomes discontinuous at grazing
    // incidence. Use the overrun of the uncompressed camera as the blend weight.
    // Each constraint is evaluated independently to keep the response continuous
    // where the two sides meet the transverse rail.
    static double PreferredReach(V pivot,V dir,double full)
    {
        const double s=Chainage(pivot);
        const V n=Normal(s);
        const double r=Radial(pivot);
        const double pad=CameraPad+1.5;
        double reach=full;
        const auto consider=[&](double space,double speed)
        {
            const double overrun=speed-space/full;
            if (overrun<=0. || speed<=1.e-6) return;
            const double physical=std::max(space/speed,0.);
            const double width=Mix(.905,.79,Smooth(.22,.66,-dir.z));
            const double choice=Mix(full,physical,Smooth(0.,width,overrun));
            // Blend the two active limits at a corner. Only soften when
            // both walls obstruct the uncompressed view.
            const double soft=std::min(.16*full,.61*std::min(choice,reach))*
                              Smooth(0.,.19*full,full-std::max(choice,reach));
            reach=soft>.001?SoftenMin(reach,choice,soft):std::min(reach,choice);
        };
        consider(r-Inside-pad,-dir.dot(n));
        consider(Outside-pad-r,dir.dot(n));
        const V relative=pivot-Center();
        if (s-Lo(pad)<full*1.05)
        {
            const V normal=Forward(Lo(pad));
            consider(relative.dot(normal),-dir.dot(normal));
        }
        if (Hi(pad)-s<full*1.05)
        {
            const V normal=Forward(Hi(pad));
            consider(-relative.dot(normal),dir.dot(normal));
        }
        if (dir.z<-.0001) reach=SoftenMin(reach,(pivot.z-29.)/-dir.z,38.);
        return Bound(reach,0.,full);
    }
    // Project the optical centre itself, not the character. Near an edge the
    // camera slides tangentially as the boom comes in. Maintain a small extra
    // inset for the chord sag of a 12.76 m camera arm on a 1.75 km curve.
    static V SlideEye(V eye,double softness)
    {
        constexpr double pad=CameraPad+1.5;
        if (softness<.001) return Project(eye,pad);
        const auto clip=[softness](double x,double lo,double hi)
        {
            return SoftenMin(-SoftenMin(-x,-lo,softness),hi,softness);
        };
        return Place(clip(Chainage(eye),Lo(pad),Hi(pad)),
                     clip(Radial(eye),Inside+pad,Outside-pad),eye.z);
    }
};
} // namespace YQ
