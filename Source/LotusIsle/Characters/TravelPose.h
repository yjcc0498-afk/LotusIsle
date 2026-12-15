#pragma once
#include "CoreMinimal.h"

struct FTravelPose {
    double Run=0.;
    double Holding=0.;
    double Gaze=0.;
    double Turn=0.;
    double Reach=0.;
    double LeftFloor=0.,RightFloor=0.;
    double Pelvis=0.;
    double CastMotion=0.,ReelMotion=0.,CatchMotion=0.;
    bool bGrounded=false;
    void Advance(double dt,double phase,double gait,FVector feet,double angle,double turn,
        bool grounded,bool running,bool carrying,bool watchingCat,double work);
};
