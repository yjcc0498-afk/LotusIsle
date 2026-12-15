#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "World/Scenery.h"
#include "InputKeyEventArgs.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

using namespace Garden;
using namespace Isles;
void AIsleHUD::InjectKey(FKey key,bool pressed){
    GetOwningPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
        FInputDeviceId::CreateFromInternalId(0),key,pressed?IE_Pressed:IE_Released,pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
}
void AIsleHUD::TestShot(FString name){
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(name+TEXT(".png"))),true,false);
}
void AIsleHUD::Expect(FString name,bool ok){
    auto& qa=journeyQA;
    qa.checks++;
    if(ok)qa.passed++;else qa.failures+=name+TEXT("|");
    UE_LOG(LogTemp,Display,TEXT("TRAIL CHECK %d %s %s frame=%d pos=%s"),qa.checks,*name,ok?TEXT("OK"):TEXT("FAIL"),frame,*player.ToString());
}
namespace {
// Flood every 25 cm. Each connecting edge must pass Move's .075 m sweep.
// Only static terrain is modelled. Run the in-game traversal below as a
// second test, including the cat, player controls, ferries and moving townsfolk.
bool Reach(V from,V goal,TArray<V>& path,double distance,const UIsleWorld* w=nullptr,int site=-1){
    path.Reset();
    const ERegion area=Locate(from);
    V origin=Wild(area)?Isles::Origin(area):area==ERegion::Town?River::At(0,0):area==ERegion::Egret?West:V::ZeroVector;
    constexpr int width=269,mid=width/2;
    auto encode=[&](V q){
        int x=FMath::RoundToInt((q.X-origin.X)*4)+mid;
        int y=FMath::RoundToInt((q.Y-origin.Y)*4)+mid;
        return x+y*width;
    };
    auto point=[&](int k){return floorAt(origin+V((k%width-mid)*.25,(k/width-mid)*.25,0));};
    TArray<int32> queue,previous;previous.Init(-1,width*width);
    int start=encode(from);if(!previous.IsValidIndex(start))return false;
    queue.Add(start);previous[start]=start;
    for(int i=0;i<queue.Num();i++){
        int n=queue[i];V p=n==start?floorAt(from):point(n);
        if(gap(p,goal)<=distance&&(!w||w->Nearest(p)==site)){
            while(n!=start){path.Add(point(n));n=previous[n];}
            for(int k=0;k<path.Num()/2;k++)path.Swap(k,path.Num()-1-k);
            return true;
        }
        for(int d:{1,-1,width,-width,1+width,1-width,-1+width,-1-width}){
            int j=n+d;if(!previous.IsValidIndex(j)||previous[j]!=-1)continue;
            V q=point(j);if(!valid(q)||gap(q,p)>.65||gap(q,Guide)<.61||gap(q,Garden::Tea)<.61){previous[j]=-2;continue;}
            bool ok=true;
            V last=p;
            for(int k=1;k<=5;k++){
                V a=floorAt(FMath::Lerp(p,q,k*.2));
                if(!valid(a)||fabs(last.Z-a.Z)>.399){ok=false;break;}
                last=a;
            }
            if(ok){previous[j]=n;queue.Add(j);}
        }
    }
    return false;
}
}
void AIsleHUD::LoopTest(){
    frame++;
    const bool quick=FParse::Param(FCommandLine::Get(),TEXT("QuickSurvey"));
    auto& qa=journeyQA;auto& w=*countryside;
    auto finish=[&](){
        FString result=FString::Printf(TEXT("loop_checks=%d/%d crossings=%d sites=%d visits=%x steps=%d failures=%s"),
            qa.passed,qa.checks,qa.edges,qa.reachable,w.Album->Visits,qa.steps,*qa.failures);
        UE_LOG(LogTemp,Display,TEXT("LOOP %s"),*result);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("LoopResult.txt")));
        FPlatformMisc::RequestExit(false);
    };
    if(frame==1){
        Expect(TEXT("atlas"),w.Atlas&&w.Atlas->GetRowMap().Num()==Isles::RegionCount);
        for(int i=0;i<Isles::RegionCount;i++){
            ERegion r=ERegion(i);
            Expect(FString::Printf(TEXT("row_%d"),i),!w.Row(r).Title.IsEmpty()&&Road(r,Next(r,1))&&Road(r,Next(r,-1)));
            w.Area=r;
            for(const auto& e:Trails())if(e.from==r){
                bool linked=Road(e.to,r)&&valid(e.place)&&Locate(e.place)==r&&Reach(Landing(r),e.place,qa.path,.23);
                Expect(FString::Printf(TEXT("gate_%d_%d"),i,int(e.to)),linked);
            }
            for(int j=0;j<SiteCount(r);j++){
                bool foundSite=Reach(Landing(r),Site(r,j),qa.path,2.2,&w,j);
                if(r==ERegion::Stars&&j==3)foundSite=Reach(Landing(r),Site(r,j),qa.path,.3);
                if(foundSite)qa.reachable++;
                Expect(FString::Printf(TEXT("site_%d_%d"),i,j),foundSite);
            }
        }
        w.Area=ERegion::Home;qa.path.Reset();
        if(quick){finish();return;}
    }
    // A continuous round trip, followed by the entire reverse journey and
    // the bamboo shortcut, with no relocation or unlocked fast travel.
    static const ERegion stops[]={ERegion::Home,ERegion::Town,ERegion::Bamboo,ERegion::Flowers,ERegion::Stars,ERegion::Frost,ERegion::Temple,ERegion::Egret,ERegion::Sea,ERegion::Home,
        ERegion::Sea,ERegion::Egret,ERegion::Temple,ERegion::Frost,ERegion::Stars,ERegion::Flowers,ERegion::Bamboo,ERegion::Temple,ERegion::Bamboo,ERegion::Town,ERegion::Home};
    if(frame<9)return;
    if(qa.leg==UE_ARRAY_COUNT(stops)-1){
        Expect(TEXT("ring"),w.Album->Visits==All&&player.Y<0&&!InField()&&!InTown()&&gap(player,pet)<1.9&&scenery->Elements()==0);
        Expect(TEXT("no forced tasks"),!w.Album->Encounters&&!w.Album->Keepsakes&&!invited&&!done&&heard==0);
        finish();return;
    }
    const auto from=stops[qa.leg],to=stops[qa.leg+1];
    const auto* door=Road(from,to);
    const FKey key=Wild(from)||Wild(to)?EKeys::K:to==ERegion::Town||from==ERegion::Town?EKeys::M:EKeys::N;
    if(++qa.age>740||frame>9200){Expect(TEXT("leg_timeout"),false);finish();return;}
    if(qa.stage==0){
        bool ok=Reach(player,door->place,qa.path,.81);
        if(!ok){Expect(TEXT("route_missing"),false);finish();return;}
        qa.stage=1;route=0;qa.age=0;
    }
    if(qa.stage==1){
        // Cover up to three grid edges per render, retaining every movement sweep.
        for(int stepIndex=0;stepIndex<3&&route<qa.path.Num();stepIndex++){
            V d=qa.path[route]-player;
            Move(V(d.X,d.Y,0));qa.steps++;
            if(gap(qa.path[route],player)<.055)route++;
            else{
                if(InTown()){
                    V across(0,0,0);
                    across.X=River::Bank(player)>8.4?-1.:1.;
                    Move(across*.21);
                    if(qa.age%5==0){Reach(player,door->place,qa.path,.78);route=0;}
                }
                break;
            }
        }
        if(route>=qa.path.Num()){qa.stage=2;qa.age=0;}
    }else if(qa.stage==2){
        if(qa.age==16){
            InjectKey(key,true);qa.stage=3;qa.age=0;
        }
    }else if(qa.stage==3){
        if(qa.age==1)InjectKey(key,false);
        if(qa.age==6)InjectKey(EKeys::SpaceBar,true);
        if(qa.age==7)InjectKey(EKeys::SpaceBar,false);
        if(qa.age>=15){
            bool arrivedHere=w.Area==to&&Locate(player)==to&&valid(player)&&gap(player,pet)<1.8&&!afloat&&
                (Wild(to)?scenery->Elements()>8:!scenery->Elements());
            Expect(FString::Printf(TEXT("travel_%d_%d"),int(from),int(to)),arrivedHere);
            if(!arrivedHere){finish();return;}
            qa.edges++;qa.stage=0;qa.age=0;qa.leg++;
        }
    }
}
