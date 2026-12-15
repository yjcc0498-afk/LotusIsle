#include "Save/TrailAlbum.h"
#include "World/Routes.h"
#include "NPC/Households.h"
#include "Life/Angling.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

namespace {
FString SlotName(bool test,int n){
    return FString(test?TEXT("Test_Travels34"):TEXT("Travels34"))+(n?TEXT("_B"):TEXT("_A"));
}
UTrailAlbum* LegacyAlbum(const TArray<uint8>& bytes){
    // Travels34 was always written by UE5. Reject missing GVAS headers instead
    // of asking the engine to interpret the bytes as a pre-versioned save.
    if(bytes.Num()<64||bytes.Num()>1024*1024||FMemory::Memcmp(bytes.GetData(),"GVAS",4))return nullptr;
    // This native album ends with the tagged-property terminator and no GUID.
    // Avoid feeding a torn write to the UObject property reader.
    constexpr uint8 end[]={5,0,0,0,'N','o','n','e',0,0,0,0,0};
    if(FMemory::Memcmp(bytes.GetData()+bytes.Num()-sizeof(end),end,sizeof(end)))return nullptr;
    FMemoryReader reader=UGameplayStatics::StripSaveGameHeader(bytes);
    const FString path=UTrailAlbum::StaticClass()->GetPathName();
    const FTCHARToUTF8 expected(*path);
    const int64 offset=reader.Tell()-expected.Length()-1;
    if(reader.IsError()||offset<0||reader.AtEnd()||
       FMemory::Memcmp(bytes.GetData()+offset,expected.Get(),expected.Length()+1))return nullptr;
    // LoadGameFromMemory can return a partially populated object when a
    // truncated slot still has a readable header. Check the stream as well.
    FObjectAndNameAsStringProxyArchive archive(reader,true);
    auto* book=NewObject<UTrailAlbum>();
    book->Serialize(archive);
    return !archive.IsError()&&!reader.IsError()&&reader.AtEnd()?book:nullptr;
}
}

bool UTrailAlbum::Valid() const{
    using namespace Isles;
    if(Revision!=1||Generation<0||Generation>=MAX_int32-1||!(Visits&1)||(Visits&~All))return false;
    if((Encounters&~Secrets)||(Encounters&~Visits)||(Keepsakes&~Encounters)||(Photos&~Encounters))return false;
    if((Hooves&~7)||Chutes<0||Chutes>=27||(Seedlings&~7)||(Blooms&~Seedlings)||Dials<0||Dials>=27)return false;
    if(Prints<0||Prints>4||Bells<0||Bells>3||(Shells&~7))return false;
    if(Display<0||Display>=RegionCount||(Display&&!(Keepsakes&(1<<Display))))return false;
    return Wardrobe>=0&&Wardrobe<3&&Neighbours::Valid(*this)&&!(Species&~Angling::AllFish);
}

UTrailAlbum* UTrailAlbum::Open(bool test,bool& recovered,bool& incompatible,const FString& fixture){
    recovered=incompatible=false;
    UTrailAlbum* best=nullptr;
    for(int i=0;i<2;i++){
        const FString name=SlotName(test,i);
        TArray<uint8> bytes;
        if(fixture.IsEmpty()){
            if(!UGameplayStatics::DoesSaveGameExist(name,0))continue;
            UGameplayStatics::LoadDataFromSlot(bytes,name,0);
        }else{
            const FString file=fixture/TEXT("SaveGames")/(name+TEXT(".sav"));
            if(!FPaths::FileExists(file))continue;
            FFileHelper::LoadFileToArray(bytes,*file);
        }
        auto* book=LegacyAlbum(bytes);
        if(book&&book->Revision>1)incompatible=true;
        if(!book||!book->Valid()){recovered=true;continue;}
        if(!best||book->Generation>best->Generation)best=book;
    }
    // Missing slots are normal for text-only releases. Invalid slots must
    // never be presented as a successful recovery of a blank album.
    if(!best&&recovered)return nullptr;
    return best?best:NewObject<UTrailAlbum>();
}

bool UTrailAlbum::Store(bool test){
    if(!Valid())return false;
    ++Generation;
    // A failed write leaves the last good generation in the other slot.
    if(UGameplayStatics::SaveGameToSlot(this,SlotName(test,Generation%2),0))return true;
    --Generation;return false;
}
