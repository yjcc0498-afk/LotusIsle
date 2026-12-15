#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "NPC/Households.h"
#include "Misc/FileHelper.h"

void AIsleHUD::LifeStoryTest(){
    using namespace Garden;
    using namespace Neighbours;
    using Isles::ERegion;
    frame++;
    auto& w=*countryside;auto& b=*w.Album;
    auto& m=town.memory;
    auto tap=[&](int f,FKey k){if(frame==f||frame==f+1)InjectKey(k,frame==f);};
    auto set=[&](V p){
        player=floorAt(p);pet=floorAt(player+V(-.49,-.51,0));
        trail.Reset();trail.Add(player);angle=0;zoom=18;focus=player+Z(1.12);
        direction=heroHeading=PI;speech.Empty();messageTime=hint=0.;
    };
    if(frame==1){
        UTrailAlbum* trial=NewObject<UTrailAlbum>();
        River::FRiverMemory clock;
        clock.day=3;OnCalendar(*trial,clock);
        Expect(TEXT("street not visited"),!trial->TonicDay);
        trial->Visits|=Isles::Bit(ERegion::Town);clock.Rain(true);OnCalendar(*trial,clock);
        Expect(TEXT("leave dye choice open"),!Resting(*trial)&&clock.cloth==River::ECloth::InRain);
        clock.Rain(false);OnCalendar(*trial,clock);
        Expect(TEXT("afternoon visit"),Visiting(*trial,clock)&&Resting(*trial));
        ++clock.day;OnCalendar(*trial,clock);Expect(TEXT("full day"),Resting(*trial));
        ++clock.day;OnCalendar(*trial,clock);
        Expect(TEXT("unaided recovery"),!Resting(*trial)&&(trial->Rumors&Recovered)&&!(trial->Rumors&Delivered));
        Expect(TEXT("remember soup"),Speak(*trial,clock,1).Contains(TEXT("粥")));
        trial->Rumors|=Parcel;
        Expect(TEXT("inconsistent errand"),!trial->Valid());
        ArriveAt(ERegion::Town,true);
    }
    // Walk in and out from the street on foot. Do not bypass the shop doors.
    auto visit=[&](int f,int side,FString label){
        FKey in=side>0?EKeys::D:EKeys::A,out=side>0?EKeys::A:EKeys::D;
        if(frame==f){
            set(River::Rooms::Point(side,-3.22,3.02));
            Expect(label+TEXT(" street"),valid(player)&&!InsideShop());
        }
        if(frame==f+3)InjectKey(in,true);
        if(frame==f+65){InjectKey(in,false);InjectKey(EKeys::S,true);}
        if(frame==f+79)InjectKey(EKeys::S,false);
        if(frame==f+91)Expect(label+TEXT(" room"),InsideShop()&&River::Rooms::NearWork(player)&&!shopRoof[side<0][0]->IsVisible()&&valid(pet));
        tap(f+93,EKeys::E);
        if(frame==f+98)Expect(label+TEXT(" talk"),!speech.IsEmpty()&&(b.Rumors&(side>0?Brewed:Dyed)));
        tap(f+102,EKeys::E);
        tap(f+107,EKeys::P);
        if(frame==f+135){cameraHelp=0;TestShot(label);}
        tap(f+143,EKeys::P);
        if(frame==f+146)InjectKey(EKeys::W,true);
        if(frame==f+160){InjectKey(EKeys::W,false);InjectKey(out,true);}
        if(frame==f+223)InjectKey(out,false);
        if(frame==f+233)Expect(label+TEXT(" leave"),!InsideShop()&&shopRoof[side<0][0]->IsVisible()&&valid(player)&&valid(pet));
    };
    visit(24,1,TEXT("TeaRoom"));
    visit(262,-1,TEXT("IndigoRoom"));
    if(frame==500){m.day=2;m.hour=River::EHour::Night;m.cloth=River::ECloth::Delivered;set(River::At(-8.3,-7.));}
    tap(506,EKeys::Y);tap(512,EKeys::Y);
    if(frame==521){
        Expect(TEXT("falls ill"),Resting(b)&&m.day==3&&Visiting(b,m)&&!linen->IsVisible());
        // Residents physically finish their trip before the afternoon conversation.
        for(int j=0;j<1060;j++)TownTick(1./30.);
        Expect(TEXT("soup at west door"),River::Bank(town.people[0].pos)<-9.&&gap(town.people[0].pos,town.people[1].pos)<2.4);
        set(town.people[0].pos+V(.71,-.89,0));zoom=10.;
    }
    tap(541,EKeys::E);
    if(frame==548){Expect(TEXT("Xia news"),!town.choosing&&(b.Rumors&News)&&speech.Contains(TEXT("紫苏")));TestShot(TEXT("Visiting"));}
    tap(551,EKeys::E);tap(558,EKeys::I);tap(560,EKeys::Right);tap(562,EKeys::Right);
    if(frame==566)TestShot(TEXT("TownDiary"));
    tap(569,EKeys::I);
    if(frame==575){ArriveAt(ERegion::Home,true);set(Garden::Tea+V(-.89,-.22,0));zoom=8.;}
    tap(583,EKeys::E);tap(588,EKeys::E);
    if(frame==594)Expect(TEXT("first flower chime"),(found&4)&&!(b.Rumors&Parcel));
    tap(596,EKeys::E);
    if(frame==607){Expect(TEXT("take parcel"),(b.Rumors&Parcel)&&speech.Contains(TEXT("山草")));TestShot(TEXT("MountainHerbs"));}
    tap(610,EKeys::E);
    if(frame==618){
        bool recovered=false,incompatible=false;
        auto* reopened=UTrailAlbum::Open(true,recovered,incompatible);
        Expect(TEXT("parcel reload"),reopened&&!incompatible&&!recovered&&(reopened->Rumors&Parcel)&&Resting(*reopened));
        ArriveAt(ERegion::Town,true);set(town.people[1].pos+V(.41,-.82,0));
    }
    tap(622,EKeys::E);
    if(frame==630)Expect(TEXT("hand over"),(b.Rumors&Delivered)&&!(b.Rumors&Parcel)&&Resting(b));
    tap(635,EKeys::E);tap(640,EKeys::Y);tap(645,EKeys::Y);tap(650,EKeys::Y);
    if(frame==665){
        Expect(TEXT("reopens earlier"),m.day==4&&!Resting(b)&&(b.Rumors&Recovered)&&m.cloth==River::ECloth::Delivered);
        set(town.people[1].pos+V(.47,-.56,0));
    }
    tap(667,EKeys::E);
    if(frame==674)Expect(TEXT("memory"),(b.Rumors&Thanked)&&speech.Contains(TEXT("竹叶")));
    tap(677,EKeys::E);
    if(frame==682){
        b.Visits|=Isles::Bit(ERegion::Bamboo);b.Keepsakes=b.Encounters=Isles::Bit(ERegion::Bamboo);
        set(town.people[1].pos+V(.53,-.62,0));
    }
    tap(684,EKeys::E);tap(691,EKeys::E);
    if(frame==694)Expect(TEXT("talk about deer"),(b.Rumors&DeerLeaf)&&!(b.Rumors&RumourPassed));
    tap(698,EKeys::Y);tap(702,EKeys::Y);tap(707,EKeys::Y);
    if(frame==720){
        m.umbrella=2;
        Expect(TEXT("hears story after dark"),(b.Rumors&RumourPassed)&&Speak(b,m,2).Contains(TEXT("青竹鹿")));
        Expect(TEXT("both visits recorded"),(b.Rumors&Brewed)&&(b.Rumors&Dyed)&&b.Valid()&&!w.bSaveFailed);
        FString result=FString::Printf(TEXT("lifestory_checks=%d/%d day=%d rumors=%x failures=%s"),
            journeyQA.passed,journeyQA.checks,m.day,b.Rumors,*journeyQA.failures);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("LifeStoryResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("LIFESTORY %s"),*result);
        FPlatformMisc::RequestExit(false);
    }
}
