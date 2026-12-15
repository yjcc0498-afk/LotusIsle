#pragma once
#include "CoreMinimal.h"
#include "World/Routes.h"
#include "Components/ActorComponent.h"
#include "Scenery.generated.h"

class AIsleHUD;
class UPointLightComponent;
class UIsleWorld;
class UProceduralMeshComponent;

UCLASS()
class UIsleScenery : public UActorComponent {
    GENERATED_BODY()
public:
    void Rebuild(AIsleHUD* host,Isles::ERegion r);
    void Paint(const UIsleWorld& world,FVector player,double dt,double dusk);
    void Release();
    int Elements() const {return ElementsOwned.Num();}
    Isles::ERegion Loaded=Isles::ERegion::Home;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> ElementsOwned;
    TArray<UPointLightComponent*> Beacons;
    UProceduralMeshComponent *body=nullptr,*glow=nullptr,*mist=nullptr,*flow=nullptr,*school=nullptr;
    double until=0.;
};
