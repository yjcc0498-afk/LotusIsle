#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "TrailAlbum.generated.h"

// V3.6 snapshots add a safe landing, original island progress and river story
// to the album. Legacy albums retain the zero default for JourneyVersion.
UCLASS()
class UTrailAlbum : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Revision=1;
    UPROPERTY(SaveGame) int32 Generation=0;
    UPROPERTY(SaveGame) int32 Visits=1;
    UPROPERTY(SaveGame) int32 Encounters=0;
    UPROPERTY(SaveGame) int32 Keepsakes=0;
    UPROPERTY(SaveGame) int32 Photos=0;
    UPROPERTY(SaveGame) int32 Hooves=0;
    UPROPERTY(SaveGame) int32 Chutes=0;
    UPROPERTY(SaveGame) bool bWheel=false;
    UPROPERTY(SaveGame) int32 Seedlings=0;
    UPROPERTY(SaveGame) int32 Blooms=0;
    UPROPERTY(SaveGame) int32 Dials=0;
    UPROPERTY(SaveGame) int32 Prints=0;
    UPROPERTY(SaveGame) int32 Bells=0;
    UPROPERTY(SaveGame) int32 Shells=0;
    UPROPERTY(SaveGame) int32 Display=0;
    UPROPERTY(SaveGame) int32 Wardrobe=0;
    UPROPERTY(SaveGame) int32 Rumors=0;
    UPROPERTY(SaveGame) int32 TonicDay=0;
    UPROPERTY(SaveGame) bool bClock=false;
    UPROPERTY(SaveGame) bool bQuietHUD=false;
    UPROPERTY(SaveGame) bool bPavilion=false;
    UPROPERTY(SaveGame) int32 Species=0;
    UPROPERTY(SaveGame) int32 JourneyVersion=0;
    UPROPERTY(SaveGame) int32 JourneyId=0;
    UPROPERTY(SaveGame) int64 SavedUtc=0;
    UPROPERTY(SaveGame) bool bManual=false;
    UPROPERTY(SaveGame) int32 JourneyBits=0;
    UPROPERTY(SaveGame) int32 EgretBits=0;
    UPROPERTY(SaveGame) FString GardenState;
    UPROPERTY(SaveGame) FString RiverState;
    UPROPERTY(SaveGame) FVector Footing=FVector::ZeroVector;
    UPROPERTY(SaveGame) int32 MapIndex=0;
    UPROPERTY(SaveGame) int32 WeatherIndex=0;
    UPROPERTY(SaveGame) int32 HomeWeather=0;
    UPROPERTY(SaveGame) bool bNight=false;
    UPROPERTY(SaveGame) bool bHomeNight=false;
    UPROPERTY(SaveGame) bool bGuide=false;
    UPROPERTY(SaveGame) double Facing=0.;
    UPROPERTY(SaveGame) double CameraAngle=0.;
    UPROPERTY(SaveGame) double CameraZoom=36.;
    bool Valid() const;
    static UTrailAlbum* Open(bool test,bool& recovered,bool& incompatible,const FString& fixture=FString());
    bool Store(bool test);
};
