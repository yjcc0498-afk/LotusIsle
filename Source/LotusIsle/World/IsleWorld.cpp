#include "World/IsleWorld.h"
#include "Garden.h"
#include "Puzzles/Waterworks.h"

using namespace Isles;
using namespace Garden;

void UIsleWorld::Start(bool testing){
    bTest=testing;
    // The player may choose a fresh journey. Legacy files are opened only
    // when the corresponding read-only import is selected.
    Album=NewObject<UTrailAlbum>();
    Atlas=LoadObject<UDataTable>(nullptr,TEXT("/Game/Garden/DT_Journeys.DT_Journeys"));
    if(!Atlas||Atlas->GetRowMap().Num()!=Isles::RegionCount)UE_LOG(LogTemp,Error,TEXT("Atlas row count does not match the world chart"));
}
const FTravelRow& UIsleWorld::Row(ERegion area) const{
    static const FName keys[]={TEXT("Home"),TEXT("Town"),TEXT("Bamboo"),TEXT("Flowers"),TEXT("Stars"),TEXT("Frost"),TEXT("Temple"),TEXT("Egret"),TEXT("Sea")};
    static const FTravelRow missing;
    if(!Atlas||int(area)>=Isles::RegionCount)return missing;
    const auto* row=Atlas->FindRow<FTravelRow>(keys[int(area)],TEXT("World"));
    return row?*row:missing;
}
void UIsleWorld::Commit(){
    if(bReadOnly)return;
    if(bTest)bSaveFailed=!Album->Store(true);
    else bArchiveDirty=true;
}
void UIsleWorld::Visit(ERegion area){
    if(Area==area)return;
    Event=FEncounter();
    Area=area;
    if(!Knows(Album->Visits)){Album->Visits|=Bit(area);Commit();}
}
void UIsleWorld::Weather(River::EHour hour,bool wet,bool rain){
    Sky={hour,rain,wet&&!rain};
    if(Area==ERegion::Bamboo&&Flow(Album->Chutes)==3&&wet&&!Album->bWheel){
        Album->bWheel=true;Commit();
    }
}
bool UIsleWorld::AdvanceClock(double dt){
    if(!Album->bClock)return false;
    ClockTime+=dt;
    if(ClockTime<180.)return false;
    ClockTime-=180.;
    return true;
}
bool UIsleWorld::Ripe() const {
    return Area==ERegion::Bamboo?Album->bWheel&&Album->Hooves==7:
        Area==ERegion::Flowers?Album->Blooms==7:
        Area==ERegion::Stars?Aligned(Album->Dials,false)==7:
        Area==ERegion::Frost?Album->Prints==4:
        Area==ERegion::Temple?Album->Bells==3:
        Area==ERegion::Sea&&Album->Shells==7;
}
int UIsleWorld::Nearest(V p) const{
    const int last=SiteCount(Area)-1;
    if(last<0)return -1;
    if(Event.visible&&gap(Site(Area,last),p)<(Area==ERegion::Stars?3.84:2.45))return last;
    int best=-1;
    double distance=Area==ERegion::Stars?1.7:2.27;
    for(int i=0;i<=last;i++){
        if(Area==ERegion::Stars&&i==last&&!Ripe())continue;
        double d=gap(p,Site(Area,i));
        if(d<distance){distance=d;best=i;}
    }
    return best;
}
V UIsleWorld::Guide() const{
    const UTrailAlbum& b=*Album;
    if(!Wild(Area))return Landing(Area);
    int index=SiteCount(Area)-1;
    auto first=[](int bits){return !(bits&1)?0:!(bits&2)?1:2;};
    if(Area==ERegion::Bamboo){
        if(!b.bWheel)index=3+FMath::Min(Flow(b.Chutes),2);
        else if(b.Hooves!=7)index=first(b.Hooves);
        else if(!Event.visible)index=5;
    }else if(Area==ERegion::Flowers&&b.Seedlings!=7)index=first(b.Seedlings);
    else if(Area==ERegion::Flowers&&b.Blooms!=7)index=first(b.Blooms);
    else if(Area==ERegion::Stars&&!Ripe())index=first(Aligned(b.Dials,false));
    else if(Area==ERegion::Frost)index=b.Prints;
    else if(Area==ERegion::Temple&&!Ripe())index=BellOrder(b.Bells);
    else if(Area==ERegion::Sea&&!Ripe())index=first(b.Shells);
    return Site(Area,index);
}
FString UIsleWorld::Climate() const{
    if(Area==ERegion::Sea)return Sky.LowTide()?TEXT("潮退"):TEXT("潮涨");
    if(Area==ERegion::Frost)return Sky.rain?TEXT("飞雪"):TEXT("雪霁");
    if(Sky.rain)return TEXT("细雨");
    if(Area==ERegion::Stars&&Sky.Dark()&&Ripe())return TEXT("流星夜");
    if(Sky.Dawn())return TEXT("晨雾");
    return Sky.afterRain?TEXT("雨歇"):TEXT("晴");
}
FString UIsleWorld::Hint() const{
    const UTrailAlbum& b=*Album;
    if(Event.visible)return Knows(b.Keepsakes)?TEXT("P 取景，0 看灵兽，也可以在原地静静看它。"):TEXT("跟过去，在它停留的地方按 E。");
    switch(Area){
    case ERegion::Bamboo:
        if(!b.bWheel&&Flow(b.Chutes)<3)return TEXT("东岸水车旁，从北往南转竹槽，让水流接通。");
        if(!b.bWheel)return TEXT("槽口对齐了。按 T，等一场山雨推水车。");
        if(Sky.rain||!Sky.Dawn())return TEXT("雨停时按 Y 到清晨，沿溪东找发亮的蹄印。");
        return b.Hooves==7?TEXT("水车边停步听铃，再跟着鹿过北桥。"):TEXT("晨雾里有三双青蹄印。逐一走近按 E 细看。");
    case ERegion::Flowers:
        if(b.Seedlings!=7)return TEXT("走近三座编竹花坛，按 E 播下不同的种子。");
        if(b.Blooms!=7)return TEXT("T 唤雨浇花，雨里等几息就会开花。");
        return Sky.rain||Sky.Dark()?TEXT("雨歇天亮，花房前的蝴蝶才会聚拢。"):TEXT("到花房前的蜂巢旁等候花灵蝶。");
    case ERegion::Stars:
        if(!Ripe())return TEXT("栈台三座星盘，转到金针与北面的白点相合。");
        if(Sky.rain||!Sky.Dark())return TEXT("等到无雨的灯夜，水面才映得出流星。");
        return TEXT("在湖心栈台放开方向键，等三息。");
    case ERegion::Frost:return Ripe()?TEXT("汤泉西岸，停下来观察温热的石头。"):TEXT("从望星坪往西北，按 E 顺着小爪印寻汤泉。");
    case ERegion::Temple:return Ripe()?TEXT("主殿前的莲灯里，似乎落下了一片羽毛。"):TEXT("檐下三钟，按一瓣、两瓣、三瓣的次序敲响。");
    case ERegion::Sea:
        if(!Sky.LowTide())return TEXT("清晨或薄暮海水退去，沙上的螺壳才露出来。");
        return Ripe()?TEXT("去中岛北岸的旧灯塔边，把三声潮音送回海上。"):TEXT("西、中、东三座沙洲各有一枚海螺，走近按 E。");
    default:return {};
    }
}
