#pragma once
#include "CoreMinimal.h"

struct FIsleRecord {
    int journey=0; // zero is the read-only import of the older six files
    bool manual=false,backup=false,readable=false;
    int64 stamp=0;
    FString detail;
};

struct FIsleArchive {
    enum class EPage { Main,Load,Overwrite,Discard };
    EPage page=EPage::Main;
    bool title=true,discardToTitle=false;
    FString heading,note,directory;
    TArray<FString> items,details;
    TArray<FIsleRecord> records;
    int cursor=0,first=0,current=0,next=1;
    double lastSave=0.,retryAfter=0.;
};
