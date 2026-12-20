#pragma once
#include "YQWalk.h"

namespace YQ
{
inline Controls ProbeControls(int K)
{
    Controls C;
    C.forward=(K<90 || (K>=270 && K<375))?1.:0.;
    C.right=(K>=90 && K<375)?-1.:((K>=375 && K<650)?1.:0.);
    C.sprint=K>=90 && K<650;
    C.toggle=K==112 || K==389 || K==705 || K==713 || K==721 || K==748;
    C.mouseRight=(K>=673 && K<700)?15.:0.;
    C.mouseUp=(K>=673 && K<700)?-4.:0.;
    return C;
}
} // namespace YQ
