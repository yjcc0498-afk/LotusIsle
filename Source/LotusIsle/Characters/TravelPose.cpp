#include "Characters/TravelPose.h"
#include "Garden.h"

void FTravelPose::Advance(double dt,double phase,double gait,FVector feet,double angle,double turn,
    bool grounded,bool running,bool carrying,bool watchingCat,double work){
    using namespace Garden;
    auto approach=[dt](double& value,double target,double rate){
        value=FMath::Lerp(value,target,1.-exp(-dt*rate));
    };
    bGrounded=grounded;
    approach(Run,running&&grounded?gait:0.,9.);
    approach(Holding,carrying?1.:0.,carrying?5.9:14.);
    approach(Gaze,watchingCat?.19:carrying?.28:0.,4.6);
    approach(Turn,FMath::Clamp(turn,-.72,.72),10.);
    Reach=work;
    const V ahead=R(PI*.5-angle);
    const V right=R(-angle);
    auto floor=[&](double side){
        if(!grounded)return 0.;
        const V foot=feet+ahead*(side*(.295+Run*.078)*sin(phase)*gait)+right*(side*.09);
        const double rise=height(foot)-feet.Z;
        return valid(foot)&&fabs(rise)<.415?FMath::Clamp(rise,-.213,.233):0.;
    };
    approach(LeftFloor,floor(-1.),21.);
    approach(RightFloor,floor(1.),21.);
    const double lower=FMath::Min(LeftFloor,RightFloor),upper=FMath::Max(LeftFloor,RightFloor);
    const double mid=.47*lower+.53*upper;
    approach(Pelvis,grounded?FMath::Clamp(mid-.039*gait-.031*Run,-.114,.12):0.,16.);
}
