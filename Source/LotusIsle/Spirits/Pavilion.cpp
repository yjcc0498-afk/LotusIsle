#include "Isle.h"
#include "World/LandscapeArt.h"

using namespace Garden;
using Isles::FNightVisitor;
void AIsleHUD::MakePavilion(){
    auto ghostPart=[&](const TCHAR* name){
        auto* m=Make(name);m->SetCastShadow(false);m->SetVisibility(false);return m;
    };
    silverSteps=ghostPart(TEXT("Bloom"));
    moonTimber=ghostPart(TEXT("MoonWash"));
    moonRoof=ghostPart(TEXT("MoonWash"));
    moonLantern=ghostPart(TEXT("Bloom"));
    moonRoof->SetTranslucentSortPriority(2);
    moonTimber->SetTranslucentSortPriority(1);
    auto noPlant=[](FString,FString,V,V,double,double){};
    Isles::FScene scene(Isles::ERegion::Home,noPlant);
    V o=FNightVisitor::Lantern();
    C pale=ink(0x9be3e9),teal=ink(0x478083),warm=ink(0xffcf63);
    auto& f=scene.timber;
    f.tube(o-Z(.41),o+Z(.38),2.76,2.61,teal,8);
    f.tube(o+Z(.381),o+Z(.45),2.72,2.72,pale,8);
    for(int i=0;i<8;i++){
        const auto a=(i+.5)*PI*.25;
        V left=o+R(a,2.16),right=o+R(a+PI*.25,2.16);
        f.tube(left+Z(.39),left+Z(.78),.219,.16,teal,8);
        f.tube(left+Z(.73),left+Z(3.5),.126,.103,pale,9);
        for(double h:{.83,3.05,3.19,3.31})f.tube(left+Z(h),left+Z(h+.042),.145,.145,warm,8);
        f.tube(left+Z(3.24),right+Z(3.24),.097,.093,teal);
        f.tube(left+Z(2.97),right+Z(2.97),.038,.038,warm,6);
        for(int j=0;j<5;j++){
            auto p=FMath::Lerp(left,right,.16+j*.17);
            f.tube(p+Z(2.94),p+Z(3.25),.019,.021,warm,5);
        }
        if(i==1)continue;
        for(double h:{.49,.67,1.02})f.tube(left+Z(h),right+Z(h),.054,.054,pale,7);
        for(int j=1;j<6;j++){
            V p=FMath::Lerp(left,right,j/6.);
            f.tube(p+Z(.456),p+Z(1.04),.027,.025,teal,6);
        }
    }
    scene.Roof(o+Z(3.42),2.8,2.8,1.88,true);
    f.tube(o+Z(5.21),o+Z(6.31),.174,.02,teal,9);
    for(int i=0;i<5;i++)scene.lamps.ball(o+Z(5.47+.154*i),V(.169-.022*i,.169-.022*i,.06),warm,12);
    scene.Lamp(o+Z(2.24),1.42,ink(0xffba57));
    for(int i=0;i<4;i++)f.box(o+V(0,2.26+.33*i,.37-.094*i),V(.82,.19,.053),pale);
    f.send(moonTimber);scene.tile.send(moonRoof);scene.lamps.send(moonLantern);
}

void AIsleHUD::WatchLake(double dt,bool walking){
    using Phase=FNightVisitor::EPhase;
    auto& w=*countryside;
    auto& visit=w.Visitor;
    const Phase was=visit.Phase;
    const bool home=w.Area==Isles::ERegion::Home&&!town.crossing&&!ferry&&!flight;
    const bool calmNight=night&&weather==0&&w.Album->Keepsakes;
    if(visit.Update(dt,calmNight,home,afloat,player,afloat?(boatSpeed>.055||cast>0.):walking,
                    view||Busy()||Carrying()||!speech.IsEmpty())){
        if(!w.Album->bPavilion){
            w.Album->bPavilion=true;
            w.Commit();Notice(TEXT("手记里多了一页   ·   月下归亭"));
        }
        Sound(TEXT("BellLow"));
    }
    if(visit.Phase==Phase::Watching&&was!=Phase::Watching){
        Sound(TEXT("Mew"));catMode=ECatAction::Follow;sleepClock=0.;
    }
    if(visit.IsWatching()&&!Carrying()&&!Busy()&&!walking&&!afloat&&!view&&catMode!=ECatAction::Sleep&&guideRegion<0&&hint<=0.){
        catDir=atan2(Pier.X-pet.X,Pier.Y-pet.Y);
        if(gap(player,Pier)<16.)sleepClock=0.;
    }
    const bool visible=visit.IsLit();
    if(visible!=moonTimber->IsVisible()){
        moonTimber->SetVisibility(visible);moonRoof->SetVisibility(visible);moonLantern->SetVisibility(visible);
        if(visible)Sound(TEXT("BellHigh"));
    }
    if(visit.Phase<Phase::Prints){
        if(silverSteps->IsVisible())silverSteps->SetVisibility(false);
        return;
    }
    if(cast>0.&&afloat)return;
    Form marks;
    const int last=FMath::Min(visible?36:25,int(visit.Time*8.)+(visible?25:0));
    for(int i=0;i<=last;i++){
        V p=FNightVisitor::Foot(i);
        const V d=(FNightVisitor::Foot(i+1)-p).GetSafeNormal2D(),u=V(-d.Y,d.X,0.);
        const double shimmer=sin(seconds*2.6-.51*i);
        C hue=tint(ink(i%3?0x66d9df:0xffd877),.87+.12*shimmer);
        marks.ball(p,V(.122,.113,.046),hue,9);
        if(i<23&&shimmer>.2)marks.ball(p+Z(.089+.22*shimmer),V(.017+.017*shimmer),hue,6);
        for(int k=-1;k<=1;k++)marks.ball(p+d*(.173-.028*fabs(double(k)))+u*(.113*k),V(.049,.056,.033),hue,6);
    }
    if(visible){
        V center=FNightVisitor::Lantern();
        for(int j=0;j<120;j++){
            double k=fmod(.168*seconds+.3726*j,1.);
            V q=center+R(j*2.4+k*.71,2.43+.81*cos(j*.73)+.71*k)+Z(k*(3.16+.86*sin(j*2.3))+.053);
            marks.ball(q,V(.01+.031*sq(sin(k*PI))),ink(j%3?0x86f8ee:0xffce6d),6);
        }
        for(int j=0;j<16;j++){
            double a=j*.3927+.11*seconds,d=3.45+.31*sin(seconds*.64+j*2.4);
            V q=center+R(a,d)+Z(.095+.04*sin(a*4+seconds));
            marks.ball(q,V(.137,.121,.056),ink(0x58d4d5),8);
            marks.ball(q+Z(.08),V(.059,.044,.092),ink(0xffb658),7);
        }
    }
    silverSteps->SetVisibility(true);marks.send(silverSteps);
}
