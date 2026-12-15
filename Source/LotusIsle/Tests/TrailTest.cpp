#include "Isle.h"
#include "World/IsleWorld.h"
#include "World/Scenery.h"
#include "Garden.h"
#include "Misc/FileHelper.h"

using namespace Garden;
using namespace Isles;
void AIsleHUD::TrailTest(){
    frame++;
    auto& w=*countryside;
    auto& qa=journeyQA;
    auto& b=*w.Album;
    auto tap=[&](int f,FKey k){if(frame==f||frame==f+1)InjectKey(k,frame==f);};
    auto set=[&](V p){
        player=floorAt(p);direction=heroHeading=PI;
        pet=floorAt(player+V(.69,.55,0));catMode=ECatAction::Follow;
        trail.Reset();trail.Add(player);angle=0.;zoom=24.;hint=0;messageTime=0;speech.Empty();photo=view=false;
        focus=player+Z(1.68);
    };
    auto snap=[&](int f,const TCHAR* name){if(frame==f)TestShot(name);};
    auto point=[&](int f,int i,V off){
        if(frame==f)set(Site(w.Area,i)+off);
        tap(f+2,EKeys::E);
    };
    auto scene=[&](int f,ERegion r){
        if(frame==f)ArriveAt(r,true);
        tap(f+13,EKeys::Tab);tap(f+63,EKeys::Tab);
    };
    auto picture=[&](int f,FString name){
        tap(f,EKeys::P);
        if(frame==f+18)cameraHelp=0.;
        tap(f+22,EKeys::F);
        if(frame==f+31){TestShot(name);Expect(name+TEXT("_photo"),w.Knows(b.Photos));}
        tap(f+35,EKeys::P);
    };
    if(frame==1){
        Expect(TEXT("content"),sounds.Num()==21&&w.Atlas&&w.Atlas->GetRowMap().Num()==9);
        Expect(TEXT("new album"),b.Valid()&&b.Visits==1);
        UTrailAlbum* invalid=NewObject<UTrailAlbum>();invalid->Revision=2;Expect(TEXT("future version"),!invalid->Valid());
        invalid->Revision=1;invalid->Photos=4;Expect(TEXT("reject impossible photo"),!invalid->Valid());
        invalid->Photos=0;invalid->Chutes=27;Expect(TEXT("reject broken valve"),!invalid->Valid());
    }
    tap(34,EKeys::V);tap(39,EKeys::Three);tap(43,EKeys::O);
    if(frame==51){Expect(TEXT("chart open"),chart&&chartAt==2&&b.bClock);TestShot(TEXT("TravelMap"));}
    tap(54,EKeys::O);tap(57,EKeys::Enter);
    if(frame==64)Expect(TEXT("new location only guided"),guideRegion==2&&!chart&&w.Area==ERegion::Home&&!b.bClock);
    scene(73,ERegion::Bamboo);
    snap(129,TEXT("BambooWide"));
    if(frame==142){set(At(w.Area,4.19,-3));zoom=24.;}
    snap(172,TEXT("BambooNoon"));
    point(178,0,V(.17,-.11,0));
    if(frame==184)Expect(TEXT("fog only"),!b.Hooves);
    point(185,3,V(-1.11,0,0));point(193,4,V(-1.11,0,0));point(200,4,V(-1.11,0,0));
    point(207,5,V(-1.11,0,0));
    if(frame==217)Expect(TEXT("dry wheel"),!b.bWheel&&b.Chutes==16);
    tap(220,EKeys::T);
    if(frame==229)Expect(TEXT("wheel starts"),b.bWheel&&w.Event.wheel>.0);
    snap(269,TEXT("MillRain"));
    tap(271,EKeys::T);tap(277,EKeys::Y);tap(282,EKeys::Y);tap(288,EKeys::Y);
    point(303,0,V(.23,-.4,0));point(314,1,V(.31,-.41,0));point(325,2,V(-.82,-.08,0));
    if(frame==333){Expect(TEXT("hoof marks"),b.Hooves==7&&w.Sky.Dawn()&&!w.Sky.rain);set(At(w.Area,3.73,-1.21));zoom=16.;}
    snap(361,TEXT("DeerMist"));
    if(frame==364)Expect(TEXT("deer"),w.Event.visible&&w.Knows(b.Encounters));
    picture(367,TEXT("JadeDeer"));
    if(frame==435)set(At(w.Area,-8.63,13.54));
    point(446,6,V(0,-.45,0));
    if(frame==452)Expect(TEXT("shrine"),w.Knows(b.Keepsakes));
    snap(480,TEXT("LostShrine"));
    tap(482,EKeys::Y);
    if(frame==488)Expect(TEXT("returns to forest"),!w.Event.visible);
    tap(490,EKeys::Y);tap(495,EKeys::Y);tap(500,EKeys::Y);
    if(frame==507)Expect(TEXT("deer repeat"),w.Event.visible);
    scene(512,ERegion::Flowers);snap(566,TEXT("FlowersWide"));
    point(580,0,V(0,-1.28,0));point(589,1,V(.21,-1.27,0));point(602,2,V(-1.18,0,0));
    tap(612,EKeys::E);
    if(frame==618)Expect(TEXT("two seeds one bloom"),b.Seedlings==7&&b.Blooms==4);
    tap(620,EKeys::T);snap(704,TEXT("GardenRain"));
    if(frame==744)Expect(TEXT("rain waters flowers"),b.Blooms==7&&!w.Event.visible);
    tap(746,EKeys::T);
    point(756,3,V(0,-1.24,0));
    if(frame==765)Expect(TEXT("butterfly"),w.Event.visible&&w.Knows(b.Keepsakes));
    picture(771,TEXT("SpiritWings"));
    scene(820,ERegion::Stars);snap(874,TEXT("StarsWide"));
    point(886,0,V(.4,-.24,0));tap(892,EKeys::E);
    point(899,1,V(0,-.54,0));point(908,2,V(-.44,-.36,0));tap(917,EKeys::E);
    if(frame==922){Expect(TEXT("dials"),w.Ripe()&&!w.Event.visible);set(Isles::At(w.Area,0,-1.62));}
    tap(926,EKeys::Y);tap(931,EKeys::Y);tap(936,EKeys::Y);
    if(frame==966)Expect(TEXT("whale waits"),!w.Event.visible&&w.Sky.Dark());
    if(frame==981)InjectKey(EKeys::S,true);if(frame==990)InjectKey(EKeys::S,false);
    if(frame==1038)Expect(TEXT("walking interrupts"),!w.Event.visible);
    if(frame==1088)Expect(TEXT("whale rises"),w.Event.visible);
    snap(1118,TEXT("MeteorPool"));tap(1121,EKeys::E);
    picture(1141,TEXT("StarWhale"));
    tap(1188,EKeys::Y);
    scene(1199,ERegion::Frost);snap(1251,TEXT("FrostWide"));
    point(1265,2,V(0,-1,0));
    if(frame==1273)Expect(TEXT("trail order"),b.Prints==0);
    for(int i=0;i<4;i++)point(1275+i*15,i,V(0,-.48,0));
    snap(1332,TEXT("SnowPrints"));
    point(1341,4,V(-.95,-.51,0));
    if(frame==1351)Expect(TEXT("snowcat"),w.Knows(b.Keepsakes)&&b.Prints==4);
    picture(1365,TEXT("SnowCat"));
    tap(1407,EKeys::Y);tap(1412,EKeys::Y);
    scene(1420,ERegion::Temple);snap(1471,TEXT("TempleWide"));
    point(1488,0,V(0,-1.32,0));
    if(frame==1497)Expect(TEXT("bells can retry"),b.Bells==0);
    point(1499,2,V(0,-1.32,0));point(1516,0,V(0,-1.32,0));point(1536,1,V(0,-1.32,0));
    snap(1554,TEXT("BronzeBell"));
    tap(1558,EKeys::Y);
    point(1569,3,V(0,-.98,0));
    if(frame==1578)Expect(TEXT("crane"),w.Knows(b.Keepsakes)&&b.Bells==3);
    picture(1600,TEXT("LanternCrane"));
    scene(1644,ERegion::Sea);snap(1695,TEXT("SeaNight"));
    point(1712,0,V(0,.59,0));
    if(frame==1720)Expect(TEXT("high water"),b.Shells==0);
    tap(1722,EKeys::Y);tap(1728,EKeys::Y);
    tap(1735,EKeys::Tab);snap(1782,TEXT("SeaWide"));tap(1786,EKeys::Tab);
    tap(1793,EKeys::Y);
    for(int i=0;i<3;i++)point(1803+i*16,i,V(-.51,.86,0));
    snap(1859,TEXT("SeaShells"));
    point(1862,3,V(.86,-.31,0));
    if(frame==1874)Expect(TEXT("turtle"),w.Knows(b.Keepsakes)&&b.Shells==7);
    picture(1881,TEXT("TideKeeper"));
    if(frame==1925){
        Expect(TEXT("memories"),b.Encounters==Secrets&&b.Keepsakes==Secrets&&b.Photos==Secrets);
        bool recovered=false,incompatible=false;
        auto* read=UTrailAlbum::Open(true,recovered,incompatible);
        Expect(TEXT("saved"),read&&!recovered&&!incompatible&&read->Generation==b.Generation&&read->Photos==Secrets&&read->Keepsakes==Secrets&&read->Bells==3&&read->bWheel);
    }
    tap(1929,EKeys::I);tap(1931,EKeys::Left);tap(1933,EKeys::Left);snap(1937,TEXT("FieldBook"));tap(1940,EKeys::I);
    tap(1945,EKeys::V);tap(1950,EKeys::Three);tap(1956,EKeys::Enter);
    if(frame==1998)Expect(TEXT("return via map"),w.Area==ERegion::Bamboo&&InField()&&b.Hooves==7);
    tap(2000,EKeys::SpaceBar);tap(2002,EKeys::Escape);tap(2005,EKeys::R);
    if(frame==2013){
        Expect(TEXT("reset"),!menu&&!scenery->Elements()&&!InField()&&w.Area==ERegion::Home);
        set(V(-1.7,-4.48,0));zoom=9.;
    }
    tap(2019,EKeys::Z);tap(2025,EKeys::Z);
    if(frame==2051)Expect(TEXT("display"),b.Display==2&&souvenirs->IsVisible()&&souvenirLight->IsVisible());
    snap(2078,TEXT("LeafAtHome"));
    if(frame==2087){
        FString result=FString::Printf(TEXT("trail_checks=%d/%d visits=%x creatures=%x gifts=%x photos=%x failures=%s"),
            qa.passed,qa.checks,b.Visits,b.Encounters,b.Keepsakes,b.Photos,*qa.failures);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("TrailResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("TRAIL %s"),*result);
        FPlatformMisc::RequestExit(false);
    }
}
