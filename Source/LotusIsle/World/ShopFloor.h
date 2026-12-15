#pragma once
#include "World/RiverBank.h"

// The shops are part of the same street, with no loading zone or teleport.
// Local X points into either shop, local Y points towards its north entrance.
namespace River::Rooms {
constexpr double CentreY=-5.2;
constexpr double PlankHeight=.209;
inline FVector Root(int side){
    return At(side*(13.6+fabs(Bend(CentreY+4.5)-Bend(CentreY))),CentreY,Quay);
}
inline FVector Point(int side,double depth,double across,double z=0.){
    return Root(side)+FVector(side*depth,across,PlankHeight+z);
}
inline FVector Local(FVector p,int side){
    return (p-Root(side))*FVector(side,1.,1.);
}
inline int Side(FVector p){
    return p.X>Origin?1:-1;
}
inline bool Doorway(FVector q){
    return q.Y>2.43&&q.Y<3.59;
}
inline bool InsideFloor(FVector q){
    return q.X>=-.34&&q.X<=6.23&&fabs(q.Y)<4.03;
}
inline int Inside(FVector p){
    int s=Side(p);
    return InsideFloor(Local(p,s))?s:0;
}
inline bool Walk(FVector p){
    int s=Side(p);
    FVector q=Local(p,s);
    if(q.X<1.03)return Doorway(q)&&q.X>=-4.26;
    if(q.X>5.38||fabs(q.Y)>3.47)return false;
    // The low serving table, stools and the brewing stove / two dye vats.
    if(fabs(q.X-2.58)<1.1&&fabs(q.Y+.86)<1.53)return false;
    if(fabs(q.X-4.98)<1.06&&fabs(q.Y-1.43)<1.12)return false;
    if(fabs(q.X-5.02)<.79&&fabs(q.Y+2.07)<1.12)return false;
    return true;
}
inline double Blend(FVector p){
    FVector q=Local(p,Side(p));
    if(fabs(q.Y)>4.||q.X>6.3)return 0.;
    return FMath::SmoothStep(-1.68,1.47,q.X)*(1.-FMath::SmoothStep(3.58,4.,fabs(q.Y)));
}
inline FVector Work(int side){return Point(side,4.98,1.43);}
inline bool NearWork(FVector p){
    return Inside(p)&&FVector::DistSquared2D(Work(Side(p)),p)<2.5*2.5;
}
}
