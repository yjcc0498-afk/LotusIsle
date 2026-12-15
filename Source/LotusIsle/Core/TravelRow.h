#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "TravelRow.generated.h"

// Authored in Tools/Journeys.csv. Stable row IDs are independent of Chinese names.
USTRUCT(BlueprintType)
struct FTravelRow : public FTableRowBase {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Title;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Landscape;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Legend;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Keepsake;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Suggestion;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Memory;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Bearings;
};
