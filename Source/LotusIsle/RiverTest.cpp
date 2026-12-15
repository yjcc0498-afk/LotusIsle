#include "Isle.h"
#include "Garden.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

using namespace Garden;
using namespace River;
void AIsleHUD::TownTest(){
    ++frame;
    auto& m=town.memory;
    auto key=[&](int at,FKey k,int hold=1){
        if(frame==at||frame==at+hold)GetOwningPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),k,frame==at?IE_Pressed:IE_Released,frame==at?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto shot=[](const TCHAR* n){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(FString(n)+TEXT(".png"))),true,false);};
    auto checkpoint=[&](int bit,bool ok){
        if(ok)testMask|=1<<bit;
        UE_LOG(LogTemp,Display,TEXT("RIVER check=%d pass=%d frame=%d pos=%s state=%s"),bit,int(ok),frame,*player.ToString(),*m.Encode());
    };
    auto place=[&](V q){
        player=floorAt(q);pet=floorAt(q+V(.55,.21,0));direction=PI;trail.Reset();trail.Add(player);speech.Empty();
    };
    if(frame==1){
        FRiverMemory alt,read;
        alt.Rain(true);alt.Rain(false);alt.Advance(false);alt.Advance(false);
        bool dry=alt.cloth==ECloth::Stored;
        alt.Advance(false);
        checkpoint(0,dry&&alt.cloth==ECloth::Delivered&&read.Decode(alt.Encode())&&read.Encode()==alt.Encode()&&
            !read.Decode(TEXT("ZX1 5 99 1 1 0 1 1 0 1"))&&!read.Decode(TEXT("ZX1 0 1 2 2 0 1 1 0 1")));
        place(Pier);
    }
    key(46,EKeys::M);key(82,EKeys::SpaceBar);
    if(frame==111){checkpoint(1,InTown()&&TownDock()&&!afloat&&gap(player,pet)<1.4);shot(TEXT("ZhenxiDock"));}
    key(114,EKeys::I);key(116,EKeys::Right);key(118,EKeys::Right);
    if(frame==120){checkpoint(2,journal&&riverPage&&bookPage==1);shot(TEXT("ZhenxiJournal"));}
    key(122,EKeys::I);key(127,EKeys::P);
    if(frame==132){
        focus=subject=ParasolBench+V(-1.24,0,1.26);
        lensWidth=11.4;tilt=29.;angle=78.;cameraHelp=0;
    }
    if(frame==143)shot(TEXT("UmbrellaStall"));
    if(frame==145)Preset(8);
    if(frame==166){cameraHelp=0;shot(TEXT("RiverStreet"));}
    key(170,EKeys::P);
    // Walk from the actual landing, over both bridges and back, without placing
    // the player at the checkpoints. Use the same collision steps as live input.
    const V path[]={At(6.52,-13.),At(9.55,-10.),At(9.42,-6.9),At(8.2,-4.),At(8.35,5.),
      At(8.21,13.),At(8.19,Arch),At(0,Arch),At(-8.22,Arch),At(-8.3,9.),At(-8.,-.3),At(-8.38,-6.),
      At(-8.31,-16.),At(-8.15,Timber),At(0,Timber),At(8.45,Timber),At(6.5,-18.),River::Dock};
    if(frame>=180&&frame<1130&&route<UE_ARRAY_COUNT(path)){
        V q=path[route];
        if(gap(player,q)>.118)Move((q-player).GetSafeNormal2D()*.158);
        else{
            if(route==2)checkpoint(3,TownNearby()==0);
            if(route==4)checkpoint(4,TownNearby()==2&&River::Walkable(Stall)&&!River::Walkable(ParasolBench)&&
                !River::Walkable(FruitStand)&&!River::Walkable(WestBaskets));
            if(route==7){checkpoint(5,player.Z>3.9);shot(TEXT("StoneCrossing"));}
            if(route==9)checkpoint(6,TownNearby()==4);
            if(route==11)checkpoint(7,TownNearby()==1);
            if(route==14)checkpoint(8,player.Z>1.25);
            route++;
        }
    }
    if(frame==1130){
        checkpoint(9,route==UE_ARRAY_COUNT(path)&&TownDock());
        UE_LOG(LogTemp,Display,TEXT("RIVER loop route=%d u=%.3f"),route,Bank(player));
        place(At(8.66,-6.57));zoom=10.;
    }
    key(1158,EKeys::E);
    if(frame==1161){shot(TEXT("TeaChoice"));checkpoint(10,town.choosing);}
    key(1163,EKeys::One);key(1170,EKeys::T);
    if(frame==1210){
        checkpoint(11,m.seat==1&&town.seated&&weather==1&&m.cloth==ECloth::InRain);
        shot(TEXT("TeaRain"));
    }
    key(1214,EKeys::E);
    if(frame==1220){place(At(-9.65,-6.54));zoom=14.;}
    key(1242,EKeys::E);
    if(frame==1254){checkpoint(12,m.cloth==ECloth::Helped&&!speech.IsEmpty());shot(TEXT("Dyer"));}
    key(1257,EKeys::E);key(1261,EKeys::T);key(1265,EKeys::Y);key(1270,EKeys::Y);
    if(frame==1285){checkpoint(13,m.Dark()&&m.wet&&m.cloth==ECloth::GiftReady);place(At(-9.,8.52));}
    key(1292,EKeys::E);key(1296,EKeys::E);
    if(frame==1300)place(At(17.43,24.24));
    key(1305,EKeys::E);key(1310,EKeys::E);
    if(frame==1324){checkpoint(14,m.journal==3);shot(TEXT("BambooStone"));}
    if(frame==1326){place(River::Dock);zoom=23.;}
    key(1350,EKeys::E);
    // The return ferry and the nearby boatman share this landing. Choose
    // the local boat from the same list shown to players.
    if(frame==1352||frame==1353){
        static int boatOption=INDEX_NONE;
        if(frame==1352)boatOption=actionChoices.Find(4);
        const FKey options[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        if(boatOption>=0&&boatOption<UE_ARRAY_COUNT(options))key(1352,options[boatOption]);
    }
    if(frame==1356)checkpoint(15,afloat&&InTown()&&!town.spirit);
    // A player can reach the lights with just W, then let the last wake dissipate.
    key(1357,EKeys::W,174);
    if(frame==1610)checkpoint(16,StillPool(boatPos)&&town.stillness>0.);
    if(frame==1680){checkpoint(17,town.spirit&&m.light==ELight::Seen&&m.journal==7);shot(TEXT("Guardian"));}
    key(1683,EKeys::P);key(1688,EKeys::Eight);key(1715,EKeys::F);
    if(frame==1737){checkpoint(18,m.light==ELight::Seen&&town.pendingPhoto.IsEmpty());shot(TEXT("MarketNight"));}
    key(1740,EKeys::Nine);key(1780,EKeys::F);
    if(frame==1792){checkpoint(19,m.light==ELight::Photo&&!m.CanShow());shot(TEXT("OldFerry"));}
    key(1797,EKeys::P);key(1802,EKeys::W,67);
    if(frame==1870)checkpoint(27,afloat&&boatPos.Y>Arch+2&&Waterway(boatPos)&&!town.spirit);
    key(1873,EKeys::B);
    if(frame==1888){
        checkpoint(20,TownDock()&&!afloat&&!town.spirit);
        place(At(8.95,-5.52));zoom=13.;angle=52.;
    }
    if(frame==2125)shot(TEXT("BlueCurtain"));
    if(frame==2180){
        checkpoint(21,gap(town.people[1].pos,At(8.82,-4.68))<.22&&gap(town.people[2].pos,At(10.1,-2.96))<.22);
        UE_LOG(LogTemp,Display,TEXT("RIVER Yan %s Lu %s"),*town.people[1].pos.ToString(),*town.people[2].pos.ToString());
        place(At(9.18,-5.01));
    }
    key(2184,EKeys::E);key(2188,EKeys::E);
    if(frame==2191){checkpoint(22,m.cloth==ECloth::Knot);place(At(8.37,-14.12));angle=0;}
    key(2194,EKeys::Y);
    if(frame==2294){checkpoint(23,m.CanShow());place(town.people[3].pos+V(-1.14,-.31,0));}
    key(2297,EKeys::E);
    // At the dock the second entry after the ferry is the conversation.
    key(2301,EKeys::Two);
    if(frame==2312){checkpoint(24,m.light==ELight::Told);shot(TEXT("Boatman"));}
    key(2315,EKeys::E);
    if(frame==2323){
        m=FRiverMemory{};LoadTown();
        checkpoint(25,m.seat==1&&m.cloth==ECloth::Knot&&m.light==ELight::Told&&m.journal==7&&m.day==2);
        place(River::Dock);
    }
    key(2330,EKeys::M);key(2351,EKeys::Escape);
    if(frame==2374)checkpoint(26,!InTown()&&onPier&&!afloat&&weather==0&&!night&&town.crossing==0);
    key(2380,EKeys::M);
    if(frame==2536){
        checkpoint(28,InTown()&&TownDock()&&m.seat==1&&m.light==ELight::Told&&curtain->IsVisible());
        place(town.people[2].pos+V(1.14,.09,0));
    }
    key(2538,EKeys::E);key(2541,EKeys::E);key(2546,EKeys::T);
    if(frame==2570){
        checkpoint(29,m.umbrella==1&&weather==1&&tackle->IsVisible());
        shot(TEXT("PaperUmbrella"));
    }
    key(2573,EKeys::T);
    if(frame==2578)place(town.people[2].pos+V(.72,.23,0));
    key(2579,EKeys::E);key(2582,EKeys::E);
    if(frame==2591){
        checkpoint(30,m.umbrella==2&&!town.choosing&&speech.IsEmpty());
        FString line=FString::Printf(TEXT("river_checks=%d/31 mask=%x route=%d"),FMath::CountBits(uint32(testMask)),testMask,route);
        FFileHelper::SaveStringToFile(line,*(FPaths::ProjectSavedDir()/TEXT("RiverResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("RIVER %s"),*line);
        FPlatformMisc::RequestExit(false);
    }
}
