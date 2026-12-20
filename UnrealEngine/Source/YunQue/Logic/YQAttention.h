#pragma once
#include "YQWalk.h"

namespace YQ
{
// All responses are in the costume's local space. No writing back to the
// walker, camera pivot, movement yaw or input. Positive elevation is up.
struct Attention
{
    Damped neckSide{}, neckUp{}, irisSide{}, irisUp{}, interest{};
    V visitor{};
    bool supplied=false;

    // The flying head arrives from the post-physics tick, ready for the following pose.
    void Notice(V point)
    {
        visitor=point;
        supplied=point.finite();
    }
    void Update(const Walker& w, double elapsed)
    {
        if (!std::isfinite(elapsed) || elapsed<0.) return;
        const double dt=Bound(elapsed,0.,.2);
        const V origin=w.feet+Z*167.3+X.yaw(w.face)*10.2;
        const double third=Smooth(.68,.08,w.Blend());
        const V close=(w.lens.eye-origin).yaw(-w.face);
        const double angle=std::atan2(close.y,close.x);
        const double height=std::atan2(close.z,close.flat().len());
        // Only an intentional zoom can attract a portrait glance. A wall
        // shortening the orbit arm must not trigger a turn of the head.
        const double portrait=Smooth(264.,154.,w.zoom.x)*Smooth(69.,115.,w.lens.arm)*
            Smooth(1.18,.34,std::abs(angle))*Smooth(.73,.24,std::abs(height))*
            Smooth(.8,.08,w.moving);
        double confidence=portrait;
        double turn=angle*portrait, lift=height*portrait;
        if (supplied)
        {
            const V head=(visitor-origin).yaw(-w.face);
            const double horizontal=std::atan2(head.y,head.x);
            const double vertical=std::atan2(head.z,head.flat().len());
            const double watch=Smooth(-650.,640.,head.z)*Smooth(1.84,.89,std::abs(horizontal))*
                Smooth(17700.,9400.,head.len())*Smooth(1.31,.81,std::abs(vertical))*
                (1.-portrait)*(1.-.29*w.moving-.50*w.running);
            // Ignore the submerged part of the flight. The gaze returns to
            // the path if the dragon circles behind us or we start running.
            confidence+=watch;
            turn+=horizontal*watch;
            lift+=vertical*watch;
        }
        supplied=false;
        const double focus=confidence*third;
        // A small corneal response precedes the neck. As the head catches
        // up the eyes settle back towards the centres of their sockets.
        const double x=turn*third, z=lift*third;
        irisSide.tune(Bound(x-neckSide.x,-.119*focus,.119*focus),41.,dt);
        irisUp.tune(Bound(z-neckUp.x,-.057*focus,.064*focus),39.,dt);
        neckSide.tune(Bound(.766*x,-.462*focus,.462*focus),12.4,dt);
        neckUp.tune(Bound(.689*z,-.172*focus,.155*focus),11.8,dt);
        interest.tune(focus,12.4,dt);
    }
};
} // namespace YQ
