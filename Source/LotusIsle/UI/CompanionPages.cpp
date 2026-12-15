#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "NPC/Households.h"
#include "UI/CanvasTools.h"
#include "GameFramework/PlayerController.h"

using namespace Garden;
namespace { enum { Pet,Feed,Carry,Sleep,Boat,Angle,TendPlot,Repair,Clothes,Summon,Display,Talk,Leave }; }

void AIsleHUD::OpenActions(){
    actionChoices.Reset();actionCursor=actionTop=0;
    const bool talk=!afloat&&((TownDock()&&TownNearby()>=0)||TownNearby()==5);
    const bool showPhoto=talk&&TownNearby()==3&&town.memory.CanShow();
    const bool travel=!afloat&&(onPier||AtWestPier()||TownDock()||TownNearby()==5);
    const int destination=guideRegion>=0?guideRegion:MissionRegion();
    const auto* leg=travel?FirstLeg(Isles::Locate(player),Isles::ERegion(destination)):nullptr;
    const bool guided=leg&&gap(player,leg->place)<3.1;
    if(showPhoto)actionChoices.Add(Talk);
    if(guided)actionChoices.Add(100+int(leg->to));
    if(afloat)actionChoices.Add(Boat);
    if(wild>=0||plot>=0)actionChoices.Add(TendPlot);
    if(plot>=0)actionChoices.Add(Repair);
    double aim=0.;
    if(afloat||onPier||AtWestPier()||(InField()&&Angling::CastFrom(player,aim)))actionChoices.Add(Angle);
    if(talk&&!showPhoto&&TownNearby()!=5)actionChoices.Add(Talk);
    if(!afloat&&(TownDock()||onPier||AtWestPier()))actionChoices.Add(Boat);
    for(const auto& road:Isles::Trails())if(!afloat&&road.from==Isles::Locate(player)&&gap(player,road.place)<3.1&&
        (!guided||road.to!=leg->to))actionChoices.Add(100+int(road.to));
    if(talk&&TownNearby()==5)actionChoices.Add(Talk);
    if(!afloat&&!InTown()&&!WestSide()&&!InField()&&gap(player,V(-2.01,-3.57,0))<2.67)actionChoices.Add(Display);
    if(!afloat){
        if(Carrying())actionChoices.Add(Carry);
        actionChoices.Add(Pet);
        if(!Carrying())actionChoices.Add(Carry);
        actionChoices.Add(Feed);actionChoices.Add(Clothes);actionChoices.Add(Sleep);
    }
    if(returned)actionChoices.Add(Summon);
    actionChoices.Add(Leave);
    actionsOpen=true;
}
void AIsleHUD::ChooseAction(int a){
    actionsOpen=false;
    if(a>=100){TravelTo(Isles::ERegion(a-100),false);return;}
    switch(a){
    case Pet:CatAction(ECatAction::Stroke);break;
    case Feed:CatAction(ECatAction::Eat);break;
    case Carry:HoldCat();break;
    case Sleep:CatAction(ECatAction::Sleep);break;
    case Boat:Board();break;
    case Angle:PutDown();Fish();break;
    case TendPlot:PutDown();Tend();break;
    case Repair:
        if(rank>=3)Notice(TEXT("花架、篱笆与风灯都已修好。"));
        else if(herbs<rank+2)Notice(FString::Printf(TEXT("本次修缮需 %d 株药草"),rank+2));
        else{herbs-=rank+2;++rank;Sound(TEXT("Home"));MakeGarden();SaveLife();Notice(TEXT("庭院修缮完成。"));}
        break;
    case Clothes:
        countryside->Album->Wardrobe=(countryside->Album->Wardrobe+1)%3;
        countryside->Commit();ApplyBookLook();Notice(TEXT("换好衣装了。"));break;
    case Talk:PutDown();TownAct();break;
    case Summon:
        if(!returned){Notice(TEXT("先在栖鹭洲完成归曲，再唤白鹭同行。"));break;}
        companion=!companion;SaveWest();Sound(TEXT("ReedNote"));
        Notice(companion?TEXT("白鹭闻声飞来。"):TEXT("白鹭振翅远去。"));break;
    case Display:{
        auto& book=*countryside->Album;
        if(!book.Keepsakes){Notice(TEXT("空着的小木几，刚好能放一件远行带回的礼物。"));break;}
        do{book.Display=(book.Display+1)%Isles::RegionCount;}while(book.Display&&!(book.Keepsakes&(1<<book.Display)));
        RefreshSouvenir();countryside->Commit();
        Notice(book.Display?TEXT("案头换上「")+countryside->Row(Isles::ERegion(book.Display)).Keepsake+TEXT("」"):TEXT("暂时收好案头的纪念物。"));
        break;
    }
    }
}
bool AIsleHUD::ContextAction(){
    if(cast>0.){Fish();return true;}
    if(afloat){OpenActions();return true;}
    if(InField()){
        if(countryside->Nearest(player)>=0)return false;
        if(auto road=Isles::Nearby(countryside->Area,player)){TravelTo(road->to,false);return true;}
    }else if(InTown()){
        if(TownDock()){OpenActions();return true;}
        if(TownNearby()==5&&(town.memory.journal&2)&&Isles::Nearby(countryside->Area,player)){OpenActions();return true;}
        if(InsideShop()||TownNearby()>=0)return false;
        if(auto road=Isles::Nearby(countryside->Area,player)){TravelTo(road->to,false);return true;}
    }else if(WestSide()){
        if(WestNearby()>=0&&!AtWestPier())return false;
    }else{
        if(nearby>=0&&!(nearby==1&&(found&1)))return false;
        if(wild>=0||plot>=0){OpenActions();return true;}
    }
    OpenActions();return true;
}
bool AIsleHUD::AuxiliaryInput(){
    auto pc=GetOwningPlayerController();
    auto key=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    if(key(EKeys::F1)&&!photo&&!view&&!town.choosing&&!town.seated&&!menu&&!Busy()&&cast<=0.&&speech.IsEmpty()){
        if(chart||journal)BookPointer(false);
        helpOpen=!helpOpen;actionsOpen=false;chart=journal=false;return true;
    }
    if(helpOpen){
        if(key(EKeys::Escape)){helpOpen=false;return true;}
        if(key(EKeys::Left)||key(EKeys::Right))helpPage=1-helpPage;
        if(key(EKeys::F)){
            guideActive=!guideActive;guideRegion=-1;guideReplan=0.;hint=0.;
            guidePath.Reset();
        }
        if(key(EKeys::H)){countryside->Album->bQuietHUD=!countryside->Album->bQuietHUD;countryside->Commit();}
        if(helpPage==1){
            if(key(EKeys::T)||key(EKeys::Y)||key(EKeys::X)||key(EKeys::L)){
                const FKey pressed=key(EKeys::T)?EKeys::T:key(EKeys::Y)?EKeys::Y:key(EKeys::X)?EKeys::X:EKeys::L;
                helpOpen=false;
                if(pressed==EKeys::X){
                    if(afloat)Notice(TEXT("先靠岸，再换装。"));else ChooseAction(Clothes);
                    return true;
                }
                if(pressed==EKeys::Y){
                    if(afloat)Notice(TEXT("先靠岸，再等候下一时辰。"));else AdvanceTime(true);
                    return true;
                }
                if(pressed==EKeys::L){ChooseAction(Summon);return true;}
                if(InField()){
                    weather=weather==1?0:1;
                    town.memory.Rain(weather==1,Neighbours::Resting(*countryside->Album));SaveTown();
                    FieldWeather();
                    Notice(countryside->Area==Isles::ERegion::Frost?(weather==1?TEXT("山间飘起细雪。"):TEXT("雪停了。")):
                           weather==1?TEXT("雨落山林，溪水渐满。"):TEXT("雨收了，草间还留着水珠。"));
                }else if(InTown()){
                    weather=weather==1?0:1;TownWeather();hint=0;
                    if(weather==1){town.spirit=false;town.stillness=0.;}
                    Notice(weather==1?TEXT("雨落枕溪，柳梢沾满水珠。"):TEXT("雨收云开，河面渐渐平静。"));
                }else{
                    weather=(weather+1)%5;if(weather==2||weather==3)night=false;
                }
            }
        }
        return true;
    }
    if(actionsOpen){
        if(key(EKeys::Escape)){actionsOpen=false;return true;}
        const int count=actionChoices.Num();
        if(key(EKeys::Down)||key(EKeys::S)||key(EKeys::MouseScrollDown))actionCursor=(actionCursor+1)%count;
        if(key(EKeys::Up)||key(EKeys::W)||key(EKeys::MouseScrollUp))actionCursor=(actionCursor+count-1)%count;
        actionTop=FMath::Clamp(actionTop,actionCursor-VisibleChoices+1,actionCursor);
        if(key(EKeys::E)||key(EKeys::Enter)){ChooseAction(actionChoices[actionCursor]);return true;}
        const FKey keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        for(int i=0;i<FMath::Min(actionChoices.Num(),int(UE_ARRAY_COUNT(keys)));i++)if(key(keys[i])){ChooseAction(actionChoices[i]);break;}
        return true;
    }
    return false;
}

void AIsleHUD::DrawAuxiliary(float W,float H,float S){
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    ui.Rect(0,0,W,H,FLinearColor(0,0,0,.4f));
    double x=W*.5-475,y=H*.5-290;
    ui.Art("Page",x-35,y-13,1020,609);
    ui.Text(TEXT("游览帮助"),x+40,y+24,34,ui.Paper);
    ui.Text(helpPage?TEXT("←  2 / 2    环境与更多  →"):TEXT("←  1 / 2    常用操作  →"),x+390,y+38,20,ui.Gold);
    ui.Line(x+40,y+81,870);
    const TCHAR* basic[][2]={
        {TEXT("W A S D / Shift"),TEXT("移动 / 跑步，滚轮调整镜头距离")},
        {TEXT("E"),TEXT("互动或打开动作，↑ ↓ 选择，E 确认，Esc 取消")},
        {TEXT("F"),TEXT("开启持续主线指引，目标完成后自动更新")},
        {TEXT("I / V"),TEXT("行囊 / 山海图，Q、E 换页，也可用鼠标点选")},
        {TEXT("P"),TEXT("摄影模式，F 留影，P 返回游览")},
        {TEXT("E 按住 / 松开"),TEXT("钓鱼时收线 / 放松，保持拉力处于安全区间")},
        {TEXT("Esc / F1"),TEXT("取消或小憩 / 打开与关闭本页")}
    };
    const TCHAR* more[][2]={
        {TEXT("T / Y"),TEXT("切换天候 / 等到下一时辰，按键会关闭本页")},
        {TEXT("X / L"),returned?TEXT("换装 / 唤白鹭，也可用 E 动作选择"):TEXT("换装 / 白鹭同行需先完成栖鹭洲归曲")},
        {TEXT("Q C / Home"),TEXT("环绕镜头 / 镜头回正，Tab 进入观景")},
        {TEXT("G H J O"),TEXT("摸猫、喂鱼、趴睡、抱猫，可用 E 动作选择代替")},
        {TEXT("R B U"),TEXT("钓鱼或种植、乘船、修缮，可用 E 动作选择代替")},
        {TEXT("M N K / Z"),TEXT("渡口与山路 / 案头换纪念物，E 也可选择过路")},
        {TEXT("摄影模式"),TEXT("0 此地，1–9 取景，上下俯角，左右移焦")}
    };
    for(int i=0;i<7;i++){
        ui.Text(helpPage?more[i][0]:basic[i][0],x+43,y+106+i*53,22,ui.Gold);
        ui.Text(helpPage?more[i][1]:basic[i][1],x+280,y+108+i*53,20,ui.Paper);
    }
    ui.Line(x+40,y+495,870);
    ui.Text(FString::Printf(TEXT("F  主线指引 %s      H  游览界面 %s      ← → 翻页      F1 / Esc 返回"),guideActive?TEXT("开"):TEXT("关"),countryside->Album->bQuietHUD?TEXT("隐藏"):TEXT("显示")),W*.5,y+523,19,ui.Gold,true);
}

void AIsleHUD::DrawInventory(float W,float H,float S){
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    const auto& b=*countryside->Album;
    const double x=W*.5-503,y=H*.5-257;
    ui.Text(TEXT("随身之物     ·     鱼种记录在左侧鱼谱"),W*.5,y+25,19,ui.Gold,true);
    struct FItem {FString Name,Count,Use;};
    TArray<FItem> items={
        {TEXT("鲜鱼"),FString::FromInt(fishBag),TEXT("钓获后放入鱼篓，可喂栗子")},
        {TEXT("金盏草"),FString::FromInt(herbs),TEXT("栽种、收获与庭院修缮所需")},
        {TEXT("油纸伞"),town.memory.umbrella==1?TEXT("随身"):TEXT("未携带"),TEXT("向枕溪镇陆伯借取，雨中撑开")},
        {TEXT("衣装"),TEXT("3 套"),TEXT("听荷 / 霜枫 / 月白，合上手记后按 E 换装")}
    };
    if((b.Rumors&Neighbours::Parcel)&&!(b.Rumors&(Neighbours::Delivered|Neighbours::Recovered)))
        items.Add({TEXT("山草包"),TEXT("1"),TEXT("捎给枕溪镇染坊的阿砚")});
    for(int i=2;i<Isles::RegionCount;i++)if(b.Keepsakes&(1<<i))items.Add({countryside->Row(Isles::ERegion(i)).Keepsake,b.Display==i?TEXT("正在陈列"):TEXT("已收藏"),countryside->Row(Isles::ERegion(i)).Title+TEXT("的纪念物")});
    for(int i=0;i<items.Num();i++){
        const auto& item=items[i];double xx=x+(i%2)*511,yy=y+71+(i/2)*70;
        ui.Art("Toast",xx,yy,492,65,.78f);
        ui.Icon(i==0?1:i==1?11:i==3?18:2,xx+19,yy+16,33,ui.Gold);
        ui.Text(item.Name,xx+71,yy+5,21,ui.Paper);ui.Text(item.Count,xx+379,yy+7,18,ui.Gold);
        ui.Text(item.Use,xx+71,yy+34,17,ui.Paper.CopyWithNewOpacity(.8f));
    }
    ui.Text(TEXT("← →  翻阅手记"),x-28,y+542,18,ui.Paper);
}

void AIsleHUD::DrawActionList(float W,float H,float S){
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    const V actor=Project(World(player+Z(2.16)));
    const int count=actionChoices.Num(),rows=FMath::Min(VisibleChoices,count);
    const double px=actor.X/S,py=actor.Y/S;
    const double x=FMath::Clamp(px+386<W?px+61:px-355,26.,W-320.);
    const double y=FMath::Clamp(py-39.,171.,H-rows*50.-112.);
    const TCHAR* talk=TownNearby()==5?TEXT("重读竹林石刻"):TownNearby()!=3?TEXT("与身旁街坊交谈"):town.memory.CanShow()?TEXT("向老周出示照片"):TEXT("与老周交谈");
    const TCHAR* names[]={TEXT("摸摸栗子"),TEXT("喂栗子一尾鱼"),Carrying()?TEXT("放下栗子"):TEXT("抱起栗子"),TEXT("让栗子休息"),afloat?TEXT("靠岸返航"):TEXT("乘小舟"),TEXT("抛竿钓鱼"),TEXT("照料药草"),TEXT("修缮庭院"),TEXT("换一套衣装"),companion?TEXT("放飞同行白鹭"):TEXT("唤白鹭同行"),TEXT("更换案头纪念"),talk,TEXT("离开")};
    const int icons[]={9,1,8,8,5,6,11,17,18,4,16,7,10};
    ui.Key(TEXT("E"),px-17,FMath::Clamp(py-30.,116.,H-150.),34);
    for(int j=0;j<rows;j++){
        const int i=j+actionTop,a=actionChoices[i];
        const bool active=i==actionCursor;
        const double v=y+50*j;
        const FString label=a>=100?TEXT("前往 ")+countryside->Row(Isles::ERegion(a-100)).Title:FString(names[a]);
        if(active)ui.Art("Glow",x-23,v-14,305,76,.72f);
        ui.Art(active?"Active":"Card",x,v,294,49);
        const C dye=active?ui.Ink:ui.Gold;
        ui.Icon(a>=100?5:icons[a],x+21,v+12,25,dye);
        ui.Text(label,x+62,v+10,20,active?ui.Ink:ui.Paper);
        if(i<9)ui.Text(FString::FromInt(i+1),x+239,v+13,16,dye,true);
    }
    const double bottom=y+rows*50+4;
    ui.Art("Toast",x+3,bottom,277,35,.92f);
    ui.Text(FString::Printf(TEXT("↑ ↓  %d / %d     E 确认    Esc 返回"),actionCursor+1,count),x+135,bottom+7,15,ui.Paper,true);
    if(actionTop>0)ui.Text(TEXT("↑"),x+142,y-24,20,ui.Gold,true);
}
