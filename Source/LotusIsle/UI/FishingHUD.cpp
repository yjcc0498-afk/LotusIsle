#include "Isle.h"
#include "Garden.h"
#include "UI/CanvasTools.h"

void AIsleHUD::DrawFishing(float W,float H,float S){
    using namespace Angling;
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    const auto& a=angling;
    const double x=W*.5-330,y=H-176;
    ui.Art("Toast",x,y,660,146);
    const bool fight=a.Phase==EPhase::Fighting;
    FString title=a.Phase==EPhase::Casting?TEXT("抛 竿"):a.Phase==EPhase::Waiting?TEXT("观察浮标，等鱼咬钩"):a.Phase==EPhase::Bite?TEXT("咬钩了！立即按 E 提竿"):fight?TEXT("与鱼周旋"):a.Phase==EPhase::Landing?TEXT("收 鱼"):TEXT("鱼正在挣脱……");
    ui.Text(title,W*.5,y+10,25,ui.Gold,true);
    if(fight){
        ui.Text(TEXT("拉力"),x+22,y+47,18,ui.Paper);
        ui.Rect(x+95,y+50,535,14,FLinearColor(.25f,.17f,.16f,1));
        ui.Rect(x+95+535*.2,y+50,535*.6,14,FLinearColor(.31f,.43f,.30f,1));
        ui.Rect(x+95+535*a.Tension-2,y+46,4,22,ui.Gold);
        ui.Text(TEXT("收线"),x+22,y+79,18,ui.Paper);
        ui.Rect(x+95,y+84,535,6,FLinearColor(.08f,.17f,.18f,1));ui.Rect(x+95,y+84,535*a.Progress,6,ui.Gold);
        ui.Text(a.Tension>.8?TEXT("拉力太高，松开 E 放线！"):a.Tension<.2?TEXT("鱼线松了，按住 E 收线！"):a.Surge>.78?TEXT("鱼在冲刺，留意拉力，适时松开 E"):TEXT("按住 E 收线，松开缓解拉力 · 安全区间内更稳"),W*.5,y+107,18,ui.Paper,true);
    }else{
        if(a.Phase==EPhase::Bite){ui.Rect(x+38,y+63,584,6,FLinearColor(.08f,.17f,.18f,1));ui.Rect(x+38,y+63,584*Garden::sat(1.-(cast-bite)/1.75),6,ui.Gold);}
        ui.Text(a.Phase==EPhase::Bite?TEXT("浮标沉下后 1.75 秒内提竿，错过鱼会游走"):a.Phase==EPhase::Landing?TEXT("已放入行囊 · I 可查看物品"):
            a.Phase==EPhase::Escaped?(a.Time==0.?TEXT("错过了咬钩时机，下次浮标下沉就按 E"):TEXT("鱼脱钩了，下次让拉力留在绿色区域")):
            TEXT("水下的鱼会靠近鱼饵 · 等浮标明显下沉"),W*.5,y+82,19,ui.Paper,true);
    }
    ui.Text(TEXT("Esc 收起钓竿   ·   E / R / 鼠标左键可提竿与控线"),W*.5,H-22,16,ui.Paper,true);
}
