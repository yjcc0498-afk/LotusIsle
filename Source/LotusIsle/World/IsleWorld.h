#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "World/Routes.h"
#include "Spirits/NightVisitor.h"
#include "Core/TravelRow.h"
#include "Save/TrailAlbum.h"
#include "RiverTown.h"
#include "IsleWorld.generated.h"

namespace Isles {
struct FResponse {
    FString words;
    FName note;
    bool bRemember=false;
    FResponse(FString text=FString(),FName sound=NAME_None,bool save=false)
        :words(MoveTemp(text)),note(sound),bRemember(save){}
};
struct FConditions {
    River::EHour hour=River::EHour::Noon;
    bool rain=false,afterRain=false;
    bool Dawn() const {return hour==River::EHour::Morning;}
    bool Dark() const {return hour==River::EHour::Night;}
    bool LowTide() const {return Dawn()||hour==River::EHour::Sunset;}
};
struct FEncounter {
    bool visible=false;
    double time=0.,quiet=0.,motion=0.,wheel=0.,lastNote=0.;
    double plantTime[3]={};
    int bell=-1;
    V location=V::ZeroVector;
};
}

UCLASS()
class UIsleWorld : public UWorldSubsystem {
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TObjectPtr<UTrailAlbum> Album;
    UPROPERTY(Transient) TObjectPtr<UDataTable> Atlas;
    Isles::ERegion Area=Isles::ERegion::Home;
    Isles::FConditions Sky;
    Isles::FEncounter Event;
    Isles::FNightVisitor Visitor;
    double Elapsed=0.,ClockTime=0.;
    bool bTest=false,bReadOnly=false,bSaveFailed=false,bRecovered=false;
    bool bArchiveDirty=false;
    void Start(bool testing);
    void Commit();
    void Visit(Isles::ERegion area);
    const FTravelRow& Row(Isles::ERegion area) const;
    const FTravelRow& Here() const {return Row(Area);}
    bool Knows(int mask) const {return (mask&Isles::Bit(Area))!=0;}
    bool Ripe() const;
    int Nearest(FVector p) const;
    FVector Guide() const;
    FString Hint() const;
    FString Prompt(int site) const;
    FString Climate() const;
    Isles::FResponse Observe(FVector p);
    Isles::FResponse Update(double dt,FVector p,bool walking,bool freeze);
    bool CanMeet() const;
    FVector Subject() const;
    bool AdvanceClock(double dt);
    void Weather(River::EHour hour,bool wet,bool rain);
};
