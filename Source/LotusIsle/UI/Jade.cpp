#include "UI/CanvasTools.h"
#include "World/IsleWorld.h"
#include "ImageUtils.h"

using namespace Garden;

void AIsleHUD::LoadJade(){
    for(const TCHAR* name:{TEXT("Page"),TEXT("Status"),TEXT("Speech"),TEXT("Chart"),TEXT("Place"),TEXT("Node"),
        TEXT("Selected"),TEXT("Glow"),TEXT("Key"),TEXT("Cloud"),TEXT("Badge"),TEXT("Card"),TEXT("Active"),
        TEXT("Rest"),TEXT("Toast"),TEXT("Stamp"),TEXT("Glyphs"),TEXT("Shade"),TEXT("Record"),TEXT("Chosen")}){
        const FString file=FPaths::ProjectContentDir()/TEXT("Jade")/(FString(name)+TEXT(".png"));
        if(auto* texture=FImageUtils::ImportFileAsTexture2D(file))jade.Add(FName(name),texture);
    }
}

void AIsleHUD::DrawCornerInfo(float W,float H,float S){
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    const bool west=WestSide()&&!afloat,river=InTown(),field=InField();
    const auto& memory=town.memory;
    const auto& place=countryside->Here();
    const FString title=place.Title;
    ui.Art("Shade",0,0,W,193,.68f);
    if(speech.IsEmpty())ui.Art("Shade",0,H,W,-105,.84f);
    ui.Art("Cloud",30,11,title.Len()>3?519:430,84,.83f);
    ui.Text(title,33,14,43,ui.Paper);
    double sealX=48+title.Len()*44;
    ui.Art("Stamp",sealX,20,29,48);
    ui.Text(TEXT("浮"),sealX+14,22,16,ui.Paper,true);
    ui.Text(TEXT("生"),sealX+14,42,16,ui.Paper,true);
    const TCHAR* hours[]={TEXT("清晨"),TEXT("午后"),TEXT("薄暮"),TEXT("灯夜")};
    const TCHAR* seasons[]={TEXT("晴昼"),TEXT("细雨"),TEXT("晨雾"),TEXT("落日"),TEXT("飘雪")};
    FString sky=night&&weather==0?TEXT("灯夜"):seasons[weather];
    if(field||river)sky=FString(hours[int(memory.hour)])+TEXT(" · ")+(field?countryside->Climate():FString(weather==1?TEXT("雨中"):memory.wet?TEXT("雨后"):TEXT("无雨")));
    ui.Icon(weather==0&&!night?14:4,34,83,24,ui.Gold);
    ui.Text(sky+TEXT("   /   T 天候    Y 时辰"),64,83,18,ui.Paper);
    const double x=W-339,y=17;
    ui.Art("Status",x,y,316,145,.96f);
    int count=FMath::CountBits(uint32(river?memory.journal:west?heard:found)&7);
    ui.Icon(field?0:12,x+17,y+13,25,ui.Gold);
    ui.Text(field?place.Landscape:river?TEXT("水底旧渡"):west?TEXT("鹭归三音"):done?TEXT("灯会已启"):TEXT("风铃归处"),x+48,y+10,23,ui.Gold);
    if(!field)ui.Text(FString::Printf(TEXT("%d / 3"),count),x+257,y+14,19,ui.Paper,true);
    ui.Line(x+22,y+47,272);
    const TCHAR* soundsAt[]={TEXT("西边瀑布 · 听泉"),TEXT("东边竹林 · 听竹"),TEXT("南岸花径 · 听霞"),TEXT("月洞门前 · 复奏归曲")};
    FString goal;
    if(field)goal=countryside->Knows(countryside->Album->Encounters)?
        place.Legend+TEXT("  ·  ")+(countryside->Knows(countryside->Album->Keepsakes)?place.Keepsake:TEXT("初遇")):TEXT("细看山水  ·  F 问栗子");
    else if(river)goal=TownGoal();
    else if(west)goal=returned?TEXT("白鹭同行 · 东渡口返航"):soundsAt[WestTarget()];
    else goal=done?TEXT("回亭中可切换昼夜"):!invited?TEXT("去见石阶旁的阿棠"):!(found&1)?TEXT("西边木栈桥 · 寻水铃"):
        !(found&2)?TEXT("古松西侧 · 寻松铃"):!(found&4)?TEXT("过东桥 · 拜访紫苏"):TEXT("登上听荷亭 · 挂风铃");
    ui.Text(goal,x+22,y+53,goal.Len()>16?16:18,ui.Paper);
    ui.Line(x+22,y+81,272);
    const int icons[]={1,11,9},values[]={fishBag,herbs,bond};
    const TCHAR* labels[]={TEXT("鱼"),TEXT("药"),TEXT("亲密")};
    for(int i=0;i<3;i++){
        const double left=x+19+i*87;
        ui.Icon(icons[i],left,y+85,22,ui.Gold);
        ui.Text(FString::Printf(TEXT("%s %d"),labels[i],values[i]),left+25,y+85,values[i]>999?14:17,ui.Paper);
    }
    ui.Line(x+22,y+110,272);
    ui.Icon(13,x+20,y+114,20,ui.Gold);
    ui.Text(afloat?TEXT("水上  ·  E 选择垂钓或返航"):field?TEXT("V 山海图   ·   F 指路"):river?TEXT("石桥东头  ·  E 查看石刻或上山"):
        west?TEXT("东渡口  ·  E 选择航线"):TEXT("西栈桥  ·  E 选择镇、洲或南海"),x+45,y+113,16,ui.Paper);
    if(!speech.IsEmpty()||cast>0)return;
    auto key=[&](double at,const TCHAR* button,const TCHAR* word,double width=29.){
        ui.Key(button,at,H-52,width);ui.Text(word,at+width+5,H-50,17,ui.Paper);
    };
    for(int i=0;i<4;i++)ui.Key(FString::Chr(TEXT("WASD")[i]),32+i*25,H-52,25);
    ui.Text(TEXT("移动"),137,H-50,17,ui.Paper);
    key(196,TEXT("Shift"),TEXT("跑"),53);
    key(293,TEXT("E"),TEXT("互动"));
    key(386,TEXT("F"),TEXT("主线指引"));
    key(W-509,TEXT("I"),TEXT("行囊"));
    key(W-419,TEXT("V"),TEXT("地图"));
    key(W-329,TEXT("P"),TEXT("摄影"));
    key(W-239,TEXT("F1"),TEXT("帮助"),36);
    key(W-141,TEXT("Esc"),TEXT("小憩"),45);
}

void AIsleHUD::DrawSpeech(float W,float H,float S){
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    const double x=(W-1140)*.5,y=H-214;
    ui.Art("Speech",x,y,1140,181);
    FString who,role;
    if(!speaker.Split(TEXT("·"),&who,&role))who=speaker;
    who.TrimStartAndEndInline();role.TrimStartAndEndInline();
    const double badgeWidth=FMath::Max(274.,who.Len()*26.+role.Len()*20.+104.);
    ui.Art("Badge",x+98,y-25,badgeWidth,54);
    if(role.IsEmpty())ui.Text(who,x+98+badgeWidth*.5,y-15,25,ui.Gold,true);
    else{
        ui.Text(who,x+131,y-15,26,ui.Gold);
        const double bar=x+149+who.Len()*27;
        ui.Rect(bar,y-10,1,24,ui.Gold);
        ui.Text(role,bar+21,y-12,21,ui.Paper);
    }
    int row=0;
    FString rest=speech;
    while(!rest.IsEmpty()){
        int n=FMath::Min(rest.Len(),34);
        if(rest.Len()>n)for(int j=n;j>n-10;j--)if(FString(TEXT("，。！？、")).Contains(rest.Mid(j-1,1))){n=j;break;}
        ui.Text(rest.Left(n),x+125,y+43+row*36,24,ui.Paper);
        rest.RightChopInline(n);++row;
    }
    ui.Gem(x+918,y+145,4);
    ui.Line(x+927,y+145,24);
    ui.Key(TEXT("E"),x+961,y+131,34);
    ui.Text(TEXT("继续"),x+1004,y+132,20,ui.Gold);
    ui.Line(x+1056,y+145,24);ui.Gem(x+1089,y+145,4);
}
