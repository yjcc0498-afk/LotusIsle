#pragma once
#include "CoreMinimal.h"

namespace Isles {
// Transient so reloading or sailing away can never consume the encounter.
struct FNightVisitor {
    enum class EPhase : uint8 { Absent, Watching, Prints, Reflection, Remembered };
    EPhase Phase=EPhase::Absent;
    double Quiet=0.,Time=0.;
    static FVector Lantern(){return {-10.,-21.65,0.};}
    static FVector Foot(int n);
    bool Update(double dt,bool clearNight,bool atHome,bool aboard,FVector player,bool walking,bool freeze);
    bool IsWatching() const {return Phase==EPhase::Watching||Phase==EPhase::Prints;}
    bool IsLit() const {return Phase>=EPhase::Reflection;}
};
}
