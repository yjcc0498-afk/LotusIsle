"""Compile production guidance and terrain functions with small non-UE adapters.

Run with python -m unittest discover -s Tools/tests -p test_guidance.py -v.
The C++ checks require g++ on PATH and never launch Unreal or touch player saves.
Rendering, input dispatch and physics still require the in-engine checks.
"""

from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
import unittest


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Source/LotusIsle"


def read(relative):
    return (SOURCE / relative).read_text(encoding="utf-8")


def without_includes(text):
    return re.sub(r"^#(?:include|pragma).*\n", "", text, flags=re.MULTILINE)


def function(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    level = 1
    end = brace + 1
    while level:
        level += (text[end] == "{") - (text[end] == "}")
        end += 1
    return text[start:end]


PRELUDE = r'''
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#define TEXT(value) L##value
using uint8=unsigned char;
using uint32=unsigned int;
using int32=int;
using TCHAR=wchar_t;
using FString=std::wstring;
constexpr double PI=3.14159265358979323846;
struct FVector {
    double X=0,Y=0,Z=0;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator*(double b)const{return {X*b,Y*b,Z*b};}
    FVector operator*(FVector b)const{return {X*b.X,Y*b.Y,Z*b.Z};}
    FVector operator/(double b)const{return {X/b,Y/b,Z/b};}
    double operator|(FVector b)const{return X*b.X+Y*b.Y+Z*b.Z;}
    double SizeSquared()const{return *this|*this;}
    double SizeSquared2D()const{return X*X+Y*Y;}
    bool IsNearlyZero()const{return SizeSquared()<1e-8;}
    static double Dist2D(FVector a,FVector b){return std::hypot(a.X-b.X,a.Y-b.Y);}
    static double DistSquared2D(FVector a,FVector b){double d=Dist2D(a,b);return d*d;}
    static const FVector ZeroVector;
};
const FVector FVector::ZeroVector{};
template<class T> struct TArray:std::vector<T>{
    using std::vector<T>::vector;
    int Num()const{return int(this->size());}
    void Add(T value){this->push_back(value);}
    void Reset(){this->clear();}
    void Init(T value,int count){this->assign(count,value);}
    bool IsValidIndex(int index)const{return index>=0&&index<Num();}
    void Swap(int a,int b){std::swap((*this)[a],(*this)[b]);}
};
struct FMath {
    template<class T>static T Min(T a,T b){return std::min(a,b);}
    template<class T>static T Min3(T a,T b,T c){return Min(Min(a,b),c);}
    template<class T>static T Clamp(T a,T lo,T hi){return std::clamp(a,lo,hi);}
    template<class T>static T Lerp(T a,T b,double t){return a+(b-a)*t;}
    static double SmoothStep(double a,double b,double t){t=Clamp((t-a)/(b-a),0.,1.);return t*t*(3.-2.*t);}
    static int RoundToInt(double value){return int(std::round(value));}
    static double RoundToDouble(double value){return std::round(value);}
};
namespace Garden {
using V=FVector;
inline double sq(double value){return value*value;}
inline double sat(double value){return FMath::Clamp(value,0.,1.);}
inline double gap(V a,V b){return V::Dist2D(a,b);}
}
'''


ADAPTERS = r'''
struct UTrailAlbum {
    int Keepsakes=0,Chutes=0,Hooves=0,Seedlings=0,Blooms=0,Dials=0,Prints=0,Bells=0,Shells=0;
    int Rumors=0,TonicDay=0;
    bool bWheel=false,bPavilion=false;
};
struct UIsleWorld {
    UTrailAlbum* Album=nullptr;
    Isles::ERegion Area=Isles::ERegion::Home;
    struct {bool visible=false;double motion=0.;FVector location{};} Event;
    struct {bool rain=false;bool Dawn()const{return true;}bool Dark()const{return false;}bool LowTide()const{return true;}} Sky;
    Isles::FNightVisitor Visitor;
    bool Knows(int bits)const{return (bits&Isles::Bit(Area))!=0;}
    int Nearest(FVector)const{return -1;}
    bool Ripe()const;
    FVector Guide()const;
    FString Hint()const;
    struct FRow {FString Title=L"next region";};
    FRow Row(Isles::ERegion)const{return {};}
};
namespace Angling {bool CastFrom(FVector,double&){return false;}}
struct AIsleHUD {
    UIsleWorld* countryside=nullptr;
    struct {
        River::FRiverMemory memory;
        struct {FVector pos;} people[4];
        bool spirit=false;
    } town;
    bool done=false,returned=false,invited=false,afloat=false,night=false,guideActive=true;
    bool carrying=false;
    bool Carrying() const { return carrying; }
    int found=0,heard=0,weather=0,guideRegion=-1;
    int wild=-1,plot=-1,nearby=-1,actionCursor=0,actionTop=0;
    bool onPier=false,actionsOpen=false;
    double cast=0.,hint=0.,guideReplan=0.;
    TArray<int> actionChoices;
    TArray<FVector> guidePath;
    bool TownDock()const;
    bool InsideShop()const;
    int TownNearby()const;
    bool AtWestPier()const{return false;}
    int WestNearby()const{return -1;}
    void Fish(){}
    void TravelTo(Isles::ERegion,bool){}
    void OpenActions();
    bool ContextAction();
    void HelpToggle();
    FVector player{},boatPos{};
    bool InField()const{return Isles::Wild(Isles::Locate(player));}
    bool InTown()const{return River::Inside(player);}
    bool WestSide()const{return Isles::Locate(player)==Isles::ERegion::Egret;}
    int WestTarget()const{return !(heard&1)?0:!(heard&2)?1:!(heard&4)?2:3;}
    int MissionRegion()const;
    FVector TownTarget()const;
    FVector MissionTarget()const;
    FString MissionText()const;
    FVector GuideTo()const;
};
using namespace Garden;
using namespace Isles;
'''


CHECKS = r'''
int checks=0,failures=0;
void expect(bool pass,const char* name){++checks;if(!pass){++failures;std::cerr<<"FAIL "<<name<<"\n";}}
bool same(V a,V b){return gap(a,b)<1e-7&&fabs(a.Z-b.Z)<1e-7;}
bool contains(FString value,const wchar_t* part){return value.find(part)!=FString::npos;}
void route(V from,V goal,const char* name){
    TArray<V> path;
    const bool found=WalkRoute(floorAt(from),goal,path);
    bool safe=found;
    V previous=floorAt(from);
    for(V next:path){
        safe=safe&&valid(next)&&gap(previous,next)<.651;
        for(int i=1;i<=5;i++){
            V p=floorAt(FMath::Lerp(previous,next,i*.2));
            V before=floorAt(FMath::Lerp(previous,next,(i-1)*.2));
            safe=safe&&valid(p)&&fabs(p.Z-before.Z)<=.399;
        }
        previous=next;
    }
    safe=safe&&gap(previous,goal)<1.5;
    expect(safe,name);
}
int main(){
    UTrailAlbum album;UIsleWorld world;world.Album=&album;
    AIsleHUD hud;hud.countryside=&world;
    hud.done=true;hud.player=River::Dock;world.Area=ERegion::Town;
    hud.town.people[0].pos=River::Tea;hud.town.people[3].pos=River::Boatman;
    auto offered=[&](int a){return std::find(hud.actionChoices.begin(),hud.actionChoices.end(),a)!=hud.actionChoices.end();};
    expect(hud.TownNearby()==3&&hud.ContextAction()&&hud.actionsOpen,"E at dock near boatman opens menu");
    expect(offered(Talk)&&offered(Boat)&&offered(100+int(ERegion::Home)),"dock offers talk, boating and return ferry");
    hud.town.people[3].pos=River::At(9.,-12.29);
    expect(hud.ContextAction()&&!offered(Talk)&&offered(Boat),"boatman out of range leaves boarding available");
    hud.player=hud.town.people[3].pos;
    expect(!hud.ContextAction(),"away from dock E talks directly");
    hud.player=River::Dock;hud.town.people[3].pos=River::Boatman;
    for(bool active:{true,false}){
        hud.guideActive=active;hud.guideRegion=int(ERegion::Sea);hud.hint=10.;hud.guideReplan=1.;
        hud.guidePath.Add(River::Dock);hud.HelpToggle();
        expect(hud.guideActive!=active&&hud.guideRegion==-1&&hud.guidePath.empty()&&!hud.hint&&!hud.guideReplan,
               "help toggle clears manual route and cat hint");
    }
    for(int cloth=0;cloth<7;cloth++)for(int hour=0;hour<4;hour++)for(int wet=0;wet<2;wet++){
        auto& memory=hud.town.memory;
        memory={};memory.cloth=River::ECloth(cloth);memory.hour=River::EHour(hour);memory.wet=wet;
        expect(same(hud.TownTarget(),River::Tea)&&contains(hud.MissionText(),L"阿夏"),"tea before town side quests and weather");
        memory.seat=1;
        expect(same(hud.TownTarget(),River::Well)&&contains(hud.MissionText(),L"柳下井"),"well before dock");
        memory.journal=1;
        expect(same(hud.TownTarget(),River::Grove)&&contains(hud.MissionText(),L"石刻"),"grove before dock");
        memory.journal=3;
        expect(same(hud.TownTarget(),wet?River::Dock:River::Grove),"rain stays at inscription then dock");
        memory.light=River::ELight::Photo;memory.photoDay=memory.day=1;
        expect(same(hud.TownTarget(),hud.town.people[3].pos)&&contains(hud.MissionText(),L"次日"),"photo waits for next day at boatman");
        memory.day=2;
        expect(contains(hud.MissionText(),L"出示照片"),"photo can be shown the next day");
    }
    hud.town.memory={};hud.town.spirit=true;hud.afloat=true;
    expect(same(hud.TownTarget(),River::Glimmer)&&contains(hud.MissionText(),L"摄影"),"visible guardian priority");
    hud.town.memory.light=River::ELight::Photo;hud.town.memory.photoDay=1;
    for(int day:{1,2}){
        hud.town.memory.day=day;
        expect(same(hud.GuideTo(),River::Dock)&&contains(hud.MissionText(),L"靠岸返航")&&!contains(hud.MissionText(),L"Y"),
               "photo aboard guides to dock before waiting or talking despite visible guardian");
        expect(hud.ContextAction()&&offered(Boat)&&!offered(Talk),"afloat E offers return without talk");
    }
    hud.town.spirit=false;hud.afloat=false;hud.town.memory={};
    for(int hour=0;hour<4;hour++)for(int resting=0;resting<3;resting++){
        auto& memory=hud.town.memory;memory.hour=River::EHour(hour);
        album.TonicDay=resting?3:0;
        album.Rumors=!resting?0:resting==2?Neighbours::Recovered:Neighbours::Soup;
        const bool visiting=resting==1&&(memory.hour==River::EHour::Noon||memory.hour==River::EHour::Sunset);
        hud.town.people[0].pos=visiting?River::At(-9.22,-5.58):River::At(10.4,-5.);
        expect(same(hud.GuideTo(),visiting?River::Tea:hud.town.people[0].pos),"tea path avoids sending players to sick house");
        expect(Neighbours::Resting(album)==(resting==1),"recovery ends rest while absent onset stays healthy");
        expect(Neighbours::Visiting(album,memory)==visiting,"soup visits occur only at noon and sunset during rest");
        expect(contains(hud.MissionText(),L"阿夏正在照料阿砚")==visiting,"tea guidance reflects the current soup visit");
        expect(contains(hud.MissionText(),L"灯夜或清晨")==visiting,"soup guidance names the next available tea hours");
        expect(contains(hud.MissionText(),L"沿路径找到阿夏")==!visiting,"tea guidance returns at morning night or recovery");
        expect(hud.MissionRegion()==int(ERegion::Town),"soup visit preserves the town main story region");
    }
    album.Rumors=album.TonicDay=0;
    hud.town.spirit=false;hud.afloat=true;hud.town.memory.seat=1;hud.town.memory.journal=3;
    hud.town.memory.wet=true;
    for(int sky : {0,2,3}){
        hud.town.memory.hour=River::EHour::Sunset;hud.weather=sky;
        expect(contains(hud.MissionText(),L"按 Y")&&!contains(hud.MissionText(),L"按 T"),"dry river sky never calls for rain");
    }
    hud.weather=1;
    expect(contains(hud.MissionText(),L"按 T 停雨"),"rainy crossing needs clear weather");
    hud.weather=0;hud.town.memory.hour=River::EHour::Night;
    hud.boatPos=River::At(0,24);
    expect(contains(hud.MissionText(),L"往南"),"overshot old ferry points south");
    hud.boatPos=River::At(0,16);
    expect(contains(hud.MissionText(),L"已到石桥前"),"still pool tells player to stop");
    hud.afloat=false;
    for(int from=0;from<RegionCount;from++)for(int to=0;to<RegionCount;to++){
        const auto* leg=FirstLeg(ERegion(from),ERegion(to));
        expect(from==to?!leg:leg&&leg->from==ERegion(from),"all chart pairs have a first leg");
        int steps=0;ERegion current=ERegion(from);
        while(current!=ERegion(to)&&steps++<RegionCount){const auto* next=FirstLeg(current,ERegion(to));if(!next)break;current=next->to;}
        expect(current==ERegion(to),"first legs reach destination without a cycle");
    }
    hud.town.memory.light=River::ELight::Told;
    expect(hud.MissionRegion()==int(ERegion::Egret),"town completion advances to egret");
    hud.returned=true;
    for(ERegion region:{ERegion::Bamboo,ERegion::Flowers,ERegion::Stars,ERegion::Frost,ERegion::Temple,ERegion::Sea}){
        expect(hud.MissionRegion()==int(region),"keepsakes follow the main journey order");
        album.Keepsakes|=Bit(region);
    }
    expect(hud.MissionRegion()==int(ERegion::Home),"all keepsakes return home");
    hud.player=V(0,-5.66,0);world.Area=ERegion::Home;hud.night=true;hud.afloat=true;
    expect(contains(hud.MissionText(),L"靠岸返航"),"premature boarding returns to cat");
    hud.afloat=false;hud.carrying=true;
    expect(contains(hud.MissionText(),L"放下栗子"),"release cat before prints");
    hud.carrying=false;hud.afloat=true;
    world.Visitor.Phase=FNightVisitor::EPhase::Reflection;
    expect(same(hud.MissionTarget(),FNightVisitor::Lantern())&&contains(hud.MissionText(),L"沿水面"),"moon pavilion aboard goal");
    hud.afloat=false;
    for(int code=0;code<27;code++){
        album={};album.Chutes=code;world.Area=ERegion::Bamboo;
        expect(same(world.Guide(),Site(ERegion::Bamboo,3+std::min(Flow(code),2))),"bamboo stays at water chutes before rain");
    }
    for(int seeds=0;seeds<8;seeds++)for(int blooms=0;blooms<8;blooms++){
        if(blooms&~seeds)continue;
        album={};album.Seedlings=seeds;album.Blooms=blooms;world.Area=ERegion::Flowers;
        const int remaining=seeds!=7?seeds:blooms;
        const int expected=remaining==7?3:!(remaining&1)?0:!(remaining&2)?1:2;
        expect(same(world.Guide(),Site(world.Area,expected)),"flower seeds precede watering goals");
    }
    V home=V(0,-5.66,0);
    for(V goal:{Garden::Guide,Pier,Pine,Garden::Tea,Hall})route(home,goal,"home main story route");
    for(V goal:{River::Tea,River::Well,River::Grove})route(River::Dock,goal,"town main story route");
    for(V goal:Chimes)route(WestPier,goal,"egret main story route");
    for(ERegion region:{ERegion::Bamboo,ERegion::Flowers,ERegion::Stars,ERegion::Frost,ERegion::Temple,ERegion::Sea}){
        for(int index=0;index<SiteCount(region);index++)route(Landing(region),Site(region,index),"field main story site route");
    }
    for(const auto& portal:Trails())route(Landing(portal.from),portal.place,"portal walking approach");
    const ERegion keepsakes[]={ERegion::Bamboo,ERegion::Flowers,ERegion::Stars,ERegion::Frost,ERegion::Temple,ERegion::Sea};
    for(int progress=0;progress<10;progress++){
        album={};hud.town.memory={};hud.done=progress>0;hud.returned=progress>2;
        hud.town.memory.light=progress>1?River::ELight::Told:River::ELight::Unknown;
        for(int i=0;i<std::min(6,std::max(0,progress-3));i++)album.Keepsakes|=Bit(keepsakes[i]);
        const ERegion expected=progress==0||progress==9?ERegion::Home:progress==1?ERegion::Town:progress==2?ERegion::Egret:keepsakes[progress-3];
        expect(hud.MissionRegion()==int(expected),"main journey stage selects its region");
        hud.guideRegion=-1;world.Event.visible=false;world.Visitor.Phase=FNightVisitor::EPhase::Absent;
        for(int current=0;current<RegionCount;current++){
            const ERegion here=ERegion(current);world.Area=here;hud.player=Landing(here);
            const auto* leg=FirstLeg(here,expected);
            expect(same(hud.GuideTo(),leg?leg->place:hud.MissionTarget()),"main journey guidance selects a local step or transfer");
            expect(contains(hud.MissionText(),L"前往 ")==(here!=expected),"main journey text agrees with current chart");
            route(hud.player,hud.GuideTo(),"main journey route from every chart");
        }
    }
    std::cout<<checks<<" guidance checks, "<<failures<<" failures\n";
    return failures?1:0;
}
'''


def production_harness():
    garden = read("Garden.h")
    routes = read("World/Routes.cpp")
    guidance = read("World/Guidance.cpp")
    households = read("NPC/Households.cpp")
    household_header = read("NPC/Households.h")
    travel = read("World/Travel.cpp")
    pages = read("UI/CompanionPages.cpp")
    isle = read("Isle.h")
    help_input = function(function(pages, "bool AIsleHUD::AuxiliaryInput"), "if(helpOpen)")
    world = read("World/IsleWorld.cpp")
    constants = garden[garden.index("inline const V Hall"):garden.index("inline double coast")]
    terrain = "\n".join(function(garden, signature) for signature in (
        "inline double coast", "inline double basin", "inline double terrace",
        "inline bool westValid", "inline double bank", "inline double land",
        "inline double height", "inline V floorAt", "inline bool valid",
    ))
    return "\n".join([
        PRELUDE,
        without_includes(read("World/Routes.h")),
        without_includes(read("World/RiverBank.h")),
        without_includes(read("World/ShopFloor.h")),
        without_includes(read("RiverTown.h")),
        "namespace Garden {" + constants + "}",
        without_includes(routes),
        "namespace Garden {" + terrain + "}",
        without_includes(read("Puzzles/Waterworks.h")),
        without_includes(read("Spirits/NightVisitor.h")),
        ADAPTERS,
        function(isle, "bool TownDock()").replace("TownDock", "AIsleHUD::TownDock"),
        function(isle, "bool InsideShop()").replace("InsideShop", "AIsleHUD::InsideShop"),
        function(read("RiverStory.cpp"), "int AIsleHUD::TownNearby").replace("{", "{using namespace River;", 1),
        re.search(r"enum \{ Pet,[^}]+\};", pages).group(),
        function(pages, "void AIsleHUD::OpenActions"),
        function(pages, "bool AIsleHUD::ContextAction"),
        "void AIsleHUD::HelpToggle()" + function(help_input, "if(key(EKeys::F))").removeprefix("if(key(EKeys::F))"),
        "namespace Neighbours {",
        re.search(r"enum EMemory\s*:\s*int32\s*\{[^}]+\};", household_header).group(),
        function(households, "bool Resting"),
        function(households, "bool Visiting"),
        "}",
        function(world, "bool UIsleWorld::Ripe"),
        function(world, "V UIsleWorld::Guide"),
        function(world, "FString UIsleWorld::Hint"),
        re.search(r"enum class ETownStep\s*\{[^}]+\};", guidance).group(),
        function(guidance, "ETownStep TownStep"),
        function(guidance, "bool WalkRoute"),
        "namespace Isles {" + function(travel, "const FPortal* FirstLeg") + "}",
        *[function(guidance, signature) for signature in (
            "int AIsleHUD::MissionRegion", "V AIsleHUD::TownTarget",
            "V AIsleHUD::MissionTarget", "FString AIsleHUD::MissionText",
        )],
        function(travel, "V AIsleHUD::GuideTo"),
        CHECKS,
    ])


class GuidanceTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("g++"), "g++ is required for the non-UE C++ checks")
    def test_production_guidance_and_walk_routes(self):
        with TemporaryDirectory(prefix="lotus-guidance-") as directory:
            cpp = Path(directory) / "guidance.cpp"
            executable = Path(directory) / "guidance.exe"
            cpp.write_text(production_harness(), encoding="utf-8")
            build = subprocess.run(
                [shutil.which("g++"), "-std=c++17", "-O2", "-finput-charset=UTF-8", str(cpp), "-o", str(executable)],
                capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=90,
            )
            self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
            result = subprocess.run(
                [str(executable)], capture_output=True, text=True,
                encoding="utf-8", errors="replace", timeout=90,
            )
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("0 failures", result.stdout)
            print(result.stdout.strip())


if __name__ == "__main__":
    unittest.main()
