#pragma once

#include "CoreMinimal.h"
#include "RiverTown.h"

class UTrailAlbum;

// A day on the river is the only clock shared with old saves. Residents can
// finish a story off camera. Optional conversations add memories, never gates.
namespace Neighbours {
enum EMemory : int32 {
    News=1, Parcel=2, Delivered=4, Recovered=8, Thanked=16,
    DeerLeaf=32, RumourPassed=64, Brewed=128, Dyed=256, Soup=512
};
constexpr int32 Known=News|Parcel|Delivered|Recovered|Thanked|DeerLeaf|RumourPassed|Brewed|Dyed|Soup;

bool Valid(const UTrailAlbum& book);
bool Resting(const UTrailAlbum& book);
bool Visiting(const UTrailAlbum& book,const River::FRiverMemory& day);
bool OnCalendar(UTrailAlbum& book,const River::FRiverMemory& day);
FVector Destination(const UTrailAlbum& book,const River::FRiverMemory& day,int person,FVector normal);
FString Speak(UTrailAlbum& book,const River::FRiverMemory& day,int person);
FString Herbalist(UTrailAlbum& book);
const TCHAR* Record(const UTrailAlbum& book);
}
