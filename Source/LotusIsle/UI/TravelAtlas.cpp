#include "UI/CanvasTools.h"
#include "World/IsleWorld.h"
#include "GameFramework/PlayerController.h"

using namespace Garden;
using namespace Isles;

namespace {
constexpr double BookWidth=1160,BookHeight=666;
constexpr int Pages[]={2,3,4,0,1};
const FVector2D Nodes[]={{335,448},{335,363},{335,277},{535,277},{535,179},
                         {335,179},{135,277},{135,448},{335,535}};
double TabCenter(int i){return 187.+204*i;}
}
void AIsleHUD::BookPointer(bool show){
    if(testing)return;
    auto pc=GetOwningPlayerController();
    pc->bShowMouseCursor=show;
    if(show)pc->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else pc->SetInputMode(FInputModeGameOnly());
}

bool AIsleHUD::BookTabs(){
    auto pc=GetOwningPlayerController();
    auto tap=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    if(tap(EKeys::Q)||tap(EKeys::E)){
        bookPage=(bookPage+(tap(EKeys::Q)?4:1))%5;
        riverPage=bookPage==1;
        return true;
    }
    if(!tap(EKeys::LeftMouseButton))return false;
    float px,py;int sx=0,sy=0;
    pc->GetViewportSize(sx,sy);
    if(pc->GetMousePosition(px,py))BookClick(px,py,sx,sy);
    return true;
}

void AIsleHUD::BookClick(double px,double py,int sx,int sy){
    if(sx<=0||sy<=0)return;
    const double scale=FMath::Min(sx/1440.,sy/810.);
    const FVector2D p((px-sx*.5)/scale+BookWidth*.5,(py-sy*.5)/scale+BookHeight*.5);
    if(p.Y>20&&p.Y<78)for(int i=0;i<5;i++)if(fabs(p.X-TabCenter(i))<94){
        bookPage=Pages[i];riverPage=bookPage==1;return;
    }
    if(bookPage==2)for(int i=0;i<RegionCount;i++)
        if(fabs(p.X-Nodes[i].X)<77&&fabs(p.Y-Nodes[i].Y)<23){chartAt=i;return;}
}

void AIsleHUD::DrawBookFrame(float W,float H,float S){
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    const double x=(W-BookWidth)*.5,y=(H-BookHeight)*.5;
    ui.Rect(0,0,W,H,C(.001f,.012f,.012f,.32f));
    ui.Art("Page",x,y,BookWidth,BookHeight);
    const TCHAR* labels[]={TEXT("山海见闻"),TEXT("溪湖鱼谱"),TEXT("随身行囊"),TEXT("岛居手记"),TEXT("枕溪手记")};
    for(int i=0;i<5;i++){
        const double u=x+TabCenter(i);
        const bool active=bookPage==Pages[i];
        if(active){
            ui.Art("Glow",u-126,y-1,252,100);
            ui.Art("Selected",u-92,y+24,184,48);
        }
        if(i)ui.Rect(u-102,y+35,1,26,ui.Gold.CopyWithNewOpacity(.68f));
        ui.Icon(i,u-65,y+33,30,active?ui.Ink:ui.Gold);
        ui.Text(labels[i],u+18,y+31,24,active?ui.Ink:ui.Paper,true);
    }
    ui.Line(x+42,y+83,1076);ui.Line(x+38,y+604,1084);
    ui.Gem(x+580,y+83,4.5);
    ui.Key(TEXT("Q"),x+731,y+616);ui.Text(TEXT("/"),x+767,y+618,18,ui.Paper);
    ui.Key(TEXT("E"),x+783,y+616);ui.Text(TEXT("切换页签"),x+822,y+618,18,ui.Paper);
    ui.Rect(x+920,y+619,1,22,ui.Gold);
    ui.Key(TEXT("Esc"),x+949,y+616,46);ui.Text(TEXT("/"),x+1003,y+618,18,ui.Paper);
    ui.Key(chart?TEXT("V"):TEXT("I"),x+1019,y+616);ui.Text(TEXT("合上"),x+1057,y+618,18,ui.Paper);
}

void AIsleHUD::DrawAtlas(float W,float H,float S){
    const auto& w=*countryside;const auto& b=*w.Album;
    const ERegion selected=ERegion(chartAt);
    const FTravelRow& row=w.Row(selected);
    const bool visited=(b.Visits&Bit(selected))!=0;
    const bool seen=Wild(selected)?(b.Encounters&Bit(selected))!=0:
        selected==ERegion::Egret?returned:selected==ERegion::Town?(town.memory.journal&4)!=0:done;
    const double x=(W-BookWidth)*.5,y=(H-BookHeight)*.5;
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    auto line=[&](FVector2D a,FVector2D d,C color,double thick){
        DrawLine((x+a.X)*S,(y+a.Y)*S,(x+d.X)*S,(y+d.Y)*S,color,thick*S);
    };
    auto prose=[&](FString s,double v,int n){
        for(int i=0;!s.IsEmpty()&&i<3;i++){
            int len=FMath::Min(n,s.Len());
            if(s.Len()>len)for(int j=len;j>n-6;j--)if(FString(TEXT("，。 ！、")).Contains(s.Mid(j-1,1))){len=j;break;}
            ui.Text(s.Left(len),x+677,y+v+i*27,19,ui.Paper);s.RightChopInline(len);
        }
    };
    ui.Text(FString::Printf(TEXT("已至  %d / 9      ·      奇遇  %d / 6      ·      留影  %d / 6"),
        FMath::CountBits(uint32(b.Visits)),FMath::CountBits(uint32(b.Encounters)),FMath::CountBits(uint32(b.Photos))),W*.5,y+94,19,ui.Gold,true);
    for(int side:{-1,1}){
        ui.Gem(W*.5+side*258,y+106,4);
        ui.Line(W*.5+(side>0?267:-315),y+106,48);
    }
    ui.Art("Chart",x+33,y+125,597,464);
    ui.Art("Place",x+635,y+125,488,464);
    for(const auto& road:Trails()){
        if(road.from>=road.to)continue;
        const auto a=Nodes[int(road.from)],z=Nodes[int(road.to)];
        const bool waterway=road.from==ERegion::Home||road.to==ERegion::Egret||road.to==ERegion::Sea;
        const bool lit=road.from==selected||road.to==selected;
        const C color=lit?ui.Gold:waterway?ui.Mint:ui.Paper;
        const int n=waterway?FMath::RoundToInt((z-a).Size()/12.):1;
        for(int j=0;j<n;j++)line(a+(z-a)*(double(j)/n),a+(z-a)*((j+(waterway?.55:1.))/n),color,lit?2.:1.3);
    }
    for(int i=0;i<RegionCount;i++){
        const auto p=Nodes[i];const auto& dest=w.Row(ERegion(i));
        const bool here=i==int(w.Area),active=i==chartAt,known=(b.Visits&(1<<i))!=0;
        const double u=x+p.X,v=y+p.Y;
        if(active)ui.Art("Glow",u-116,v-50,232,100);
        ui.Art(active?"Selected":"Node",u-77,v-22,154,44);
        const C text=active?ui.Ink:known?ui.Paper:Garden::ink(0xb3ceb1);
        if(here)ui.Icon(13,u-66,v-12,24,text);
        else ui.Text(FString::FromInt(i+1),u-54,v-14,20,text,true);
        ui.Text(dest.Title,u+12,v-15,22,text,true);
        if(here&&!active){ui.Art("Node",u-35,v+18,70,24);ui.Text(TEXT("所在"),u,v+20,14,ui.Paper,true);}
    }
    ui.Text(row.Title,x+673,y+145,35,ui.Paper);
    ui.Text(row.Landscape,x+674,y+200,20,ui.Paper);
    ui.Art("Node",x+995,y+153,103,34);
    ui.Text(selected==w.Area?TEXT("此地"):visited?TEXT("可重访"):TEXT("未到访"),x+1046,y+158,18,ui.Gold,true);
    ui.Line(x+674,y+238,410);
    prose(seen?row.Memory:row.Suggestion,250,20);
    ui.Label(seen&&Wild(selected)?row.Legend:TEXT("风物线索"),x+681,y+321,401);
    if(Wild(selected)){
        const FString gift=b.Keepsakes&Bit(selected)?row.Keepsake:TEXT("尚无收藏");
        ui.Text(FString(seen?TEXT("已相逢"):TEXT("待寻访"))+TEXT("   ·   ")+gift+
            ((b.Photos&Bit(selected))?TEXT("   ·   已留影"):TEXT("   ·   未留影")),x+695,y+358,18,ui.Paper);
    }else ui.Text(row.Legend+TEXT("   ·   ")+(seen?TEXT("已相逢"):TEXT("随缘寻访")),x+695,y+358,19,ui.Paper);
    ui.Label(TEXT("前往提示"),x+681,y+406,401);
    prose(selected==ERegion::Home?FString(TEXT("西栈桥按 E 选择枕溪镇、栖鹭洲或南海。")):
        selected==ERegion::Town?FString(TEXT("石桥东头读过石刻，按 E 选择进山。")):row.Bearings,448,20);
    ui.Line(x+677,y+520,291);
    if(chart){
        ui.Key(TEXT("O"),x+676,y+536);
        ui.Text(b.bClock?TEXT("自然流时 · 每三分钟一时辰"):TEXT("手动时辰 · 开启自然流时"),x+714,y+539,17,ui.Gold);
        ui.Text(TEXT("1–9 / 方向键 / 点选"),x+48,y+618,18,ui.Paper);
        const bool here=selected==w.Area;
        ui.Key(TEXT("F"),x+245,y+616);ui.Text(here?TEXT("收起线路"):TEXT("指路"),x+282,y+618,18,ui.Paper);
        if(!here){
            ui.Key(TEXT("Enter"),x+351,y+616,60);
            ui.Text(visited&&!afloat?TEXT("重访"):TEXT("指路"),x+419,y+618,18,ui.Paper);
        }
        ui.Text(TEXT("实线山路  ·  虚线水路"),x+493,y+619,16,ui.Mint);
    }else{
        ui.Icon(19,x+674,y+534,28,ui.Gold);
        ui.Text(TEXT("P 摄影  ·  0 此地  ·  F 留影"),x+715,y+538,17,ui.Gold);
        ui.Text(TEXT("↑ ↓ 选地点      V 打开山海图      石阶西侧可更换案头纪念"),x+46,y+618,18,ui.Paper);
    }
}
