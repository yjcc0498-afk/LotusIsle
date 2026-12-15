#pragma once
#include "CoreMinimal.h"

// Waypoints are in walking order. Only the currently visited landscape is resident.
// All charts use the same metres and axes as Garden. Small absolute offsets let the
// existing lake, walking, mirror and camera code infer a chart without global state.
namespace Isles {
using V=FVector;
enum class ERegion : uint8 { Home,Town,Bamboo,Flowers,Stars,Frost,Temple,Egret,Sea,Count };
constexpr int RegionCount=int(ERegion::Count);
constexpr int All=(1<<RegionCount)-1;
constexpr int Bit(ERegion r){return 1<<int(r);}
inline bool Wild(ERegion r){return (r>=ERegion::Bamboo&&r<=ERegion::Temple)||r==ERegion::Sea;}
inline ERegion Next(ERegion r,int step){return ERegion((int(r)+step+RegionCount)%RegionCount);}
inline V Origin(ERegion r){return V(0,160.*(r==ERegion::Sea?6:int(r)-1),0);}
inline ERegion Locate(V p){
    if(p.Y>80){
        const int n=FMath::RoundToInt(p.Y/160.);
        if(n>=1&&n<=6)return n==6?ERegion::Sea:ERegion(n+1);
    }
    return p.X>64?ERegion::Town:p.X<-25?ERegion::Egret:ERegion::Home;
}
inline V At(ERegion r,double x,double y,double z=0){return Origin(r)+V(x,y,z);}
struct FPortal {
    ERegion from;
    ERegion to;
    V place; // interaction, also the landing point for the reciprocal link
    const TCHAR* path;
};
const TArray<FPortal>& Trails();
const FPortal* Road(ERegion r,ERegion to);
const FPortal* FirstLeg(ERegion start,ERegion goal);
const FPortal* Nearby(ERegion r,V p);
V Site(ERegion r,int i); // fixed points of interest including the final observation
int SiteCount(ERegion r);
V Landing(ERegion r);
V Outlook(ERegion r);
double Height(V p);
bool Walkable(V p);
double Terrain(ERegion r,V q);
double Stream(double y);
double Rim(ERegion r,V q);
double PathDistance(ERegion r,V q);
bool Deck(ERegion r,V q,double& z);
constexpr int Secrets=Bit(ERegion::Bamboo)|Bit(ERegion::Flowers)|Bit(ERegion::Stars)|Bit(ERegion::Frost)|Bit(ERegion::Temple)|Bit(ERegion::Sea);
}
