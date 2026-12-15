#pragma once
#include "Garden.h"

namespace Isles {
inline V PoolCenter(ERegion r){
    switch(r){
        case ERegion::Temple:return At(r,-8.7,6.4,3.04);
        case ERegion::Frost:return At(r,6.1,10,3.19);
        case ERegion::Flowers:return At(r,-9.45,3.68);
        default:return Origin(r);
    }
}
// The first two channels locate the water in metres. In the spring they
// locate the stream's point of impact instead, so its ripples stay anchored.
inline Garden::C Watershed(ERegion r){
    V p=PoolCenter(r);
    switch(r){
        case ERegion::Flowers:return Garden::C(p.X,p.Y,1);
        case ERegion::Stars:return Garden::C(p.X,p.Y,2);
        case ERegion::Temple:return Garden::C(p.X,p.Y,3);
        case ERegion::Frost:return Garden::C(p.X+1.12,p.Y+.92,4);
        default:return Garden::C::Black;
    }
}
}
