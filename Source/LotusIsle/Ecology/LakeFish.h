#pragma once
#include "World/Routes.h"

namespace Isles {
// A shoal follows its leader with a short delay. The four circuits skirt
// the observatory and stay on their own side of the pier and its piles.
constexpr int LakeFishCount=16;
inline V LakeFishAt(int i,double elapsed){
    struct Circuit {double x,y,rx,ry,speed;};
    static constexpr Circuit runs[]={
        {-9.20,-.72,2.40,5.75,.201},{9.35,-.97,2.53,5.65,-.219},
        { .18,8.50,5.93,1.67,.185},{-4.45,-7.63,1.25,2.45,-.323}
    };
    const auto& lane=runs[i/4];
    const double time=elapsed-1.65*(i%4);
    // Advance a little faster around each tight bend so trailing fish
    // don't bunch up as the tangent of the ellipse gets shorter.
    const double phase=(i/4)*2.12+time*lane.speed+.034*sin(.84*time+i*.14);
    const double a=phase+(lane.rx>lane.ry?.165:-.165)*sin(2.*phase);
    const double offset=.38*(i%2?1.:-1.)+.14*sin(time*.87+i);
    const double depth=.245+.038*(i%4)+.073*sin(.78*time+i*1.73);
    return At(ERegion::Stars,lane.x+(lane.rx+offset)*cos(a),
              lane.y+(lane.ry+offset)*sin(a),-depth);
}
}
