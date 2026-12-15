#pragma once
#include "CoreMinimal.h"

namespace River {
using V=FVector;
constexpr double Origin=116., Quay=.94, Span=5.25, Arch=22., Timber=-22.;
inline double Bend(double y){return -5.4*sin(y*.052);}
inline V At(double u,double y,double z=0.){return V(Origin+Bend(y)+u,y,z);}
inline double Bank(V p){return p.X-Origin-Bend(p.Y);}
}
