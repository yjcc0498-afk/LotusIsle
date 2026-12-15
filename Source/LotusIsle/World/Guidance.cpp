#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "World/Routes.h"
#include "NPC/Households.h"
#include "UI/CanvasTools.h"

using namespace Garden;
using namespace Isles;
namespace {
enum class ETownStep { Tea,Well,Grove,Rain,Dock,Guardian,Photo,Complete };
ETownStep TownStep(const River::FRiverMemory& memory,bool spirit){
    if(memory.light==River::ELight::Told)return ETownStep::Complete;
    if(memory.light==River::ELight::Photo)return ETownStep::Photo;
    if(spirit)return ETownStep::Guardian;
    if(!memory.seat)return ETownStep::Tea;
    if(!(memory.journal&1))return ETownStep::Well;
    if(!(memory.journal&2))return ETownStep::Grove;
    return memory.wet?ETownStep::Dock:ETownStep::Rain;
}
bool WalkRoute(V from,V goal,TArray<V>& path){
    path.Reset();
    const ERegion area=Locate(from);
    const V origin=Wild(area)?Origin(area):area==ERegion::Town?River::At(0,0):area==ERegion::Egret?West:V::ZeroVector;
    constexpr int width=269,mid=width/2;
    auto encode=[&](V p){return FMath::RoundToInt((p.X-origin.X)*4)+mid+(FMath::RoundToInt((p.Y-origin.Y)*4)+mid)*width;};
    auto point=[&](int k){return floorAt(origin+V((k%width-mid)*.25,(k/width-mid)*.25,0));};
    TArray<int> parents,queue;parents.Init(-1,width*width);
    const int start=encode(from);if(!parents.IsValidIndex(start))return false;
    parents[start]=start;queue.Add(start);
    for(int head=0;head<queue.Num();head++){
        int n=queue[head];V p=n==start?floorAt(from):point(n);
        if(gap(p,goal)<1.5){
            for(;n!=start;n=parents[n])path.Add(point(n));
            for(int i=0;i<path.Num()/2;i++)path.Swap(i,path.Num()-1-i);
            return true;
        }
        for(int d:{1,-1,width,-width,width+1,width-1,-width+1,-width-1}){
            int j=n+d;if(!parents.IsValidIndex(j)||parents[j]!=-1)continue;
            V q=point(j);
            if(!valid(q)||gap(q,p)>.65||gap(q,Garden::Guide)<.61||gap(q,Garden::Tea)<.61){parents[j]=-2;continue;}
            bool safe=true;V last=p;
            for(int k=1;k<=5;k++){
                V a=floorAt(FMath::Lerp(p,q,k*.2));
                if(!valid(a)||fabs(last.Z-a.Z)>.399){safe=false;break;}last=a;
            }
            if(safe){parents[j]=n;queue.Add(j);}
        }
    }
    return false;
}
}

int AIsleHUD::MissionRegion() const{
    if(!done)return int(ERegion::Home);
    if(town.memory.light!=River::ELight::Told)return int(ERegion::Town);
    if(!returned)return int(ERegion::Egret);
    for(ERegion r:{ERegion::Bamboo,ERegion::Flowers,ERegion::Stars,ERegion::Frost,ERegion::Temple,ERegion::Sea})
        if(!(countryside->Album->Keepsakes&Bit(r)))return int(r);
    return int(ERegion::Home);
}

V AIsleHUD::TownTarget() const{
    switch(TownStep(town.memory,town.spirit)){
        case ETownStep::Tea:
            return Neighbours::Visiting(*countryside->Album,town.memory)?River::Tea:town.people[0].pos;
        case ETownStep::Well:return River::Well;
        case ETownStep::Grove:case ETownStep::Rain:return River::Grove;
        case ETownStep::Photo:return afloat?River::Dock:town.people[3].pos;
        case ETownStep::Guardian:return River::Glimmer;
        default:return afloat?River::Glimmer:River::Dock;
    }
}

V AIsleHUD::MissionTarget() const{
    if(InField()){
        if(countryside->Area==ERegion::Bamboo&&countryside->Event.visible&&countryside->Event.motion<4.9)
            return countryside->Event.location;
        return countryside->Guide();
    }
    if(InTown())return TownTarget();
    if(WestSide())return Chimes[WestTarget()];
    if(!done)return !invited?Garden::Guide:!(found&1)?Pier:!(found&2)?Pine:!(found&4)?Garden::Tea:Hall;
    const auto phase=countryside->Visitor.Phase;
    if(afloat&&phase>=FNightVisitor::EPhase::Reflection)return FNightVisitor::Lantern();
    return phase>=FNightVisitor::EPhase::Prints?Pier:V(0,-5.66,0);
}

FString AIsleHUD::MissionText() const{
    const int target=guideRegion>=0?guideRegion:MissionRegion();
    if(target!=int(Locate(player)))return TEXT("前往 ")+countryside->Row(ERegion(target)).Title+TEXT(" · 沿金色路径走到渡口或路牌，E 选择过路");
    if(InField()){
        if(countryside->Event.visible&&!countryside->Knows(countryside->Album->Keepsakes))
            return countryside->Area==ERegion::Bamboo&&countryside->Event.motion<4.9?TEXT("跟随青竹鹿，它会等你 · 到旧碑处按 E 拾起纪念物"):TEXT("灵兽已出现 · 沿路径靠近，按 E 收下纪念物");
        return countryside->Hint();
    }
    if(InTown()){
        const auto& m=town.memory;
        switch(TownStep(m,town.spirit)){
            case ETownStep::Photo:
                if(afloat)return TEXT("已拍下旧渡 · 按 E 选择「靠岸返航」，回东岸渡口");
                return m.CanShow()?TEXT("沿路径找到老周 · 按 E 出示照片"):TEXT("已拍下旧渡 · Y 等到次日，再把相片给老周");
            case ETownStep::Guardian:return TEXT("P 进入摄影，9 对准旧渡，F 拍下衔灯鲤，再按 P 返回");
            case ETownStep::Tea:
                if(Neighbours::Visiting(*countryside->Album,m))
                    return TEXT("阿夏正在照料阿砚 · 按 Y 等到灯夜或清晨，再去茶铺找她按 E 选座");
                return TEXT("沿路径找到阿夏 · E 交谈，再按 1 或 2 选择茶座");
            case ETownStep::Well:return TEXT("过桥去柳下井 · E 查看井沿的鱼纹");
            case ETownStep::Grove:return TEXT("去石桥东头的竹林石刻 · E 查看旧渡线索");
            case ETownStep::Rain:return TEXT("在竹林石刻旁 T 唤一场雨，雨落后再转晴 · F1 查看天候操作");
            case ETownStep::Complete:return TEXT("旧渡留影已交给老周 · V 可自由选路，F 返回主线指引");
            default:
                if(weather==1)return afloat?TEXT("先靠岸 · 按 T 停雨，灯夜再乘舟寻找旧渡"):TEXT("沿路径去渡口 · 按 T 停雨，等灯夜再乘舟");
                if(!m.Dark())return afloat?TEXT("先靠岸 · 按 Y 等到灯夜，再乘舟寻找旧渡"):TEXT("沿路径去渡口 · 按 Y 等到灯夜，E 选择乘舟");
                return afloat?(boatPos.Y>20.55?TEXT("往南划回石桥前 · 在平静水面松开方向键"):River::StillPool(boatPos)?TEXT("已到石桥前 · 松开方向键，等水静下来"):TEXT("沿河向北划到石桥前 · 松开方向键等水静下来")):TEXT("沿路径去渡口 · E 选择乘小舟，向北寻找旧渡");
        }
    }
    if(WestSide())return heard==7?TEXT("到月洞门前 E 复奏归曲 · 1 泉、2 竹、3 霞"):TEXT("沿路径寻找下一处声音 · E 聆听泉、竹、霞");
    if(!done)return !invited?TEXT("先去石阶旁见阿棠 · E 交谈"):!(found&1)?TEXT("去西栈桥 · E 拾取水铃"):!(found&2)?TEXT("去古松西侧 · E 拾取松铃"):!(found&4)?TEXT("过红桥找紫苏 · E 交谈"):TEXT("登上听荷亭 · E 挂起风铃");
    if(countryside->Album->bPavilion)return TEXT("主线旅程已完成 · 可继续留影、钓鱼与修缮庭院，V 自由选路");
    if(afloat&&countryside->Visitor.Phase==FNightVisitor::EPhase::Absent)
        return TEXT("按 E 选择「靠岸返航」 · 先回到石阶下，再等栗子带路");
    if(Carrying())return TEXT("按 O 放下栗子 · 晴朗的灯夜，在石阶下站定等它带路");
    if(!night||weather!=0)return TEXT("按 Y 等到晴朗的灯夜 · 和栗子在石阶下停一会儿");
    if(countryside->Visitor.Phase==FNightVisitor::EPhase::Absent)return TEXT("到石阶下松开方向键 · 等栗子望向湖面，银色脚印就会出现");
    return countryside->Visitor.IsLit()?(afloat?TEXT("沿水面接近银灯 · 松开方向键，静候月亭出现"):TEXT("西栈桥 E 选择乘舟 · 靠近水上的银灯，松桨静候月亭")):TEXT("留意栗子的目光 · 静候银色脚印，跟随它去西栈桥");
}

void AIsleHUD::UpdateGuide(double dt){
    if(!guideActive&&guideRegion<0){guidePath.Reset();return;}
    if(afloat||view||cast>0||crossingTime>0)return;
    guideReplan-=dt;
    const V goal=GuideTo();
    double nearest=guidePath.IsEmpty()?999.:gap(guidePath[0],player);
    int reached=0;
    for(int i=0;i<FMath::Min(guidePath.Num(),25);i++)if(gap(guidePath[i],player)<nearest){nearest=gap(guidePath[i],player);reached=i;}
    if(reached>0)guidePath.RemoveAt(0,reached);
    if(guideReplan<=0.&&(guideArea!=int(Locate(player))||gap(goal,guideGoal)>.75||nearest>1.3||guidePath.IsEmpty())){
        guideGoal=goal;guideArea=int(Locate(player));guideReplan=1.;
        WalkRoute(player,goal,guidePath);
    }
}

void AIsleHUD::DrawGuide(float W,float H,float S){
    if((!guideActive&&guideRegion<0)||photo||cast>0||!speech.IsEmpty())return;
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    ui.Art("Toast",W*.5-435,H-122,870,63);
    ui.Text(MissionText(),W*.5,H-110,19,ui.Gold,true);
    ui.Text(TEXT("F 更新指引   ·   F1 辅助页可关闭指引   ·   V 自由选路"),W*.5,H-84,15,ui.Paper,true);
    if(afloat)return;
    for(int i=2;i<FMath::Min(guidePath.Num(),100);i+=3){
        V p=Project(World(guidePath[i]+Z(.12)));
        if(p.X>24*S&&p.X<(W-24)*S&&p.Y>160*S&&p.Y<(H-135)*S){
            const double x=p.X/S,y=p.Y/S;
            const float glow=.82f+.18f*sin(seconds*3.-i*.14);
            ui.Rect(x-5,y-5,10,10,ui.Deep.CopyWithNewOpacity(.76f));
            ui.Rect(x-3.5,y-3.5,7,7,ui.Gold.CopyWithNewOpacity(glow));
        }
    }
    V next=guidePath.IsEmpty()?GuideTo():guidePath[FMath::Min(22,guidePath.Num()-1)];
    V projected=Project(World(next+Z(.65)));
    double x=FMath::Clamp(projected.X/S,96.,W-96.),y=FMath::Clamp(projected.Y/S,186.,H-153.);
    ui.Art("Node",x-80,y-29,160,34);
    ui.Text(FString::Printf(TEXT("%s · %.0f米"),*GuideLabel(),gap(player,GuideTo())),x,y-24,17,ui.Gold,true);
}
