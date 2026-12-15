#include "UI/CanvasTools.h"
#include "World/IsleWorld.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"

using namespace Garden;

namespace {
using EArchivePage=FIsleArchive::EPage;
constexpr double RowHeight=58.,RowWidth=640.,CardHeight=54.;
constexpr int WindowRows=6;
double RowTop(int count){return 3.-FMath::Min(count,WindowRows)*RowHeight*.5;}
int ContinueIndex(const FIsleArchive& archive){
    return archive.records.IndexOfByPredicate([](const FIsleRecord& r){return r.readable;});
}
FString RowTitle(const FIsleRecord& r){
    if(!r.journey)return TEXT("旧版旅程");
    return FString::Printf(TEXT("旅程 %02d  ·  %s"),r.journey,r.manual?TEXT("手动"):TEXT("自动"));
}
}

void AIsleHUD::InitArchive(){
    auto& a=archive;
    if(a.directory.IsEmpty())a.directory=testing?
        FPaths::ProjectSavedDir()/TEXT("QA/Journeys36")/FGuid::NewGuid().ToString(EGuidFormats::Digits):
        FPaths::ProjectSavedDir()/TEXT("SaveGames/Journeys36");
    a.title=true;a.current=0;menu=true;
    BookPointer(true);RefreshArchive();ArchivePage();
}

void AIsleHUD::PauseArchive(){
    archive.title=false;menu=true;
    BookPointer(true);ArchivePage();
}

void AIsleHUD::ArchivePage(EArchivePage page){
    auto& a=archive;
    a.cursor=a.first=0;a.page=page;a.items.Reset();a.details.Reset();
    auto row=[&](const FString& name,const FString& description){
        a.items.Add(name);a.details.Add(description);
    };
    if(page==EArchivePage::Load){
        RefreshArchive();
        a.heading=TEXT("读取存档");
        for(const auto& r:a.records)row(RowTitle(r),r.detail);
        if(a.items.IsEmpty())row(TEXT("返回"),TEXT("还没有保存的旅程"));
        a.note=TEXT("按时间倒序   ·   较早的手动记录将另开旅程，原进度保留");
    }else if(page==EArchivePage::Discard){
        a.heading=TEXT("保存失败");
        row(TEXT("取消"),TEXT("保留当前进度，稍后重试"));
        row(a.discardToTitle?TEXT("仍返回标题"):TEXT("仍退出游戏"),TEXT("放弃尚未保存的进度"));
        a.note=TEXT("请检查磁盘空间或目录权限，上次存档已保留");
    }else if(page==EArchivePage::Overwrite){
        a.heading=TEXT("覆盖手动存档");
        row(TEXT("取消"),TEXT("保留上次手动记录"));
        row(TEXT("确认覆盖"),TEXT("将此刻的旅程写入手动存档"));
        a.note=FString::Printf(TEXT("仅替换旅程 %02d 的手动存档，自动存档独立保留"),a.current);
    }else if(a.title){
        a.heading=TEXT("听 荷 屿");
        const int previous=ContinueIndex(a);
        row(TEXT("继续旅程"),previous>=0?a.records[previous].detail:FString(TEXT("暂无可继续的记录")));
        row(TEXT("新的旅程"),TEXT("从听荷屿出发，保留已有存档"));
        row(TEXT("读取存档"),TEXT("选择自动、手动或旧版记录"));
        row(TEXT("离开游戏"),TEXT("返回桌面"));
        a.note=TEXT("山 海 拾 遗");
        if(previous<0)a.cursor=1;
    }else{
        a.heading=TEXT("小 憩");
        row(TEXT("继续游览"),TEXT("Esc   返回当前地点"));
        row(TEXT("手动保存"),TEXT("单独留存此刻的进度"));
        row(TEXT("读取存档"),TEXT("选择要继续的旅程"));
        row(TEXT("回听荷屿"),TEXT("R   与栗子回到石阶下"));
        row(TEXT("返回标题"),TEXT("保存进度，可重新开始"));
        row(TEXT("离开游戏"),TEXT("保存进度并返回桌面"));
        a.note=afloat?TEXT("乘舟时保存，读档将从岸边继续"):FString::Printf(TEXT("旅程 %02d   ·   %s   ·   第 %d 日"),a.current,*countryside->Here().Title,town.memory.day);
    }
}

void AIsleHUD::ReturnHome(){
    menu=false;BookPointer(false);
    guideRegion=-1;guidePath.Reset();guideReplan=0.;
    afloat=false;ArriveAt(Isles::ERegion::Home,true);
    focus=V(0,-1.2,1.85);SaveJourney();
}

void AIsleHUD::ArchiveConfirm(){
    auto& a=archive;
    const int choice=a.cursor;
    auto load=[&](int index){
        if(!OpenArchive(index))a.note=TEXT("未能开启旅程，请检查存档版本与磁盘空间");
    };
    if(a.page==EArchivePage::Load){
        if(a.records.IsEmpty()){ArchivePage();return;}
        if(!a.records[choice].readable){a.note=a.records[choice].detail;return;}
        load(choice);return;
    }
    if(a.page==EArchivePage::Discard){
        if(!choice){ArchivePage();a.cursor=a.discardToTitle?4:5;a.first=FMath::Max(0,a.cursor+1-WindowRows);return;}
        if(a.discardToTitle)InitArchive();
        else if(!testing)UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
        return;
    }
    if(a.page==EArchivePage::Overwrite){
        if(!choice){ArchivePage();a.cursor=1;return;}
    }else if(a.title){
        if(choice==0){
            const int index=ContinueIndex(a);
            if(index>=0)load(index);else a.note=TEXT("先选择「新的旅程」开始探索");
        }else if(choice==1)load(-1);
        else if(choice==2)ArchivePage(EArchivePage::Load);
        else if(!testing)UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
        return;
    }else{
        if(choice==0){menu=false;BookPointer(false);return;}
        if(choice==2){ArchivePage(EArchivePage::Load);return;}
        if(choice==3){ReturnHome();return;}
        if(choice>=4){
            if(!WriteArchive(false)){a.discardToTitle=choice==4;ArchivePage(EArchivePage::Discard);return;}
            if(choice==4)InitArchive();
            else if(!testing)UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
            return;
        }
        RefreshArchive();
        if(a.records.ContainsByPredicate([&](const FIsleRecord& r){return r.manual&&r.journey==a.current;})){
            ArchivePage(EArchivePage::Overwrite);return;
        }
    }
    const bool saved=WriteArchive(true);
    ArchivePage();a.cursor=1;
    a.note=saved?FString::Printf(TEXT("已手动保存   ·   旅程 %02d   ·   %s"),a.current,*countryside->Here().Title):
        FString(TEXT("手动保存失败，原存档已保留"));
}

bool AIsleHUD::ArchiveInput(){
    auto& a=archive;
    if(!menu){
        // Commit a complete frame, never a half-applied travel or story transition.
        if(a.current>0&&seconds>=a.retryAfter&&!crossingTime&&!town.crossing&&!flight&&!ferry&&!chorus&&
           (countryside->bArchiveDirty||seconds-a.lastSave>=30.||int(countryside->Area)!=countryside->Album->MapIndex)){
            if(!WriteArchive(false)){
                Notice(TEXT("自动保存失败，请检查磁盘空间后手动保存。"));
                a.retryAfter=seconds+30.;
            }
        }
        return false;
    }
    const auto pc=GetOwningPlayerController();
    auto key=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    if(key(EKeys::Escape)||key(EKeys::RightMouseButton)){
        if(a.page==EArchivePage::Discard){
            a.cursor=0;ArchiveConfirm();
        }else if(a.page!=EArchivePage::Main){
            const bool load=a.page==EArchivePage::Load;
            ArchivePage();a.cursor=load?2:1;
        }else if(!a.title){menu=false;BookPointer(false);}
        return true;
    }
    if(!a.title&&a.page==EArchivePage::Main&&key(EKeys::R)){ReturnHome();return true;}
    const int count=a.items.Num();
    if(!count)return true;
    if(key(EKeys::Up)||key(EKeys::W)||key(EKeys::MouseScrollUp))a.cursor=(a.cursor+count-1)%count;
    if(key(EKeys::Down)||key(EKeys::S)||key(EKeys::MouseScrollDown))a.cursor=(a.cursor+1)%count;
    a.first=FMath::Clamp(a.first,a.cursor-WindowRows+1,a.cursor);
    if(key(EKeys::LeftMouseButton)){
        float x=0,y=0;int sx=0,sy=0;
        pc->GetViewportSize(sx,sy);
        const double scale=FMath::Min(sx/1440.,sy/810.);
        if(scale>0.&&pc->GetMousePosition(x,y)&&fabs(x-sx*.5)<RowWidth*.5*scale){
            const double localY=(y-sy*.5)/scale-RowTop(count);
            const int row=FMath::FloorToInt(localY/RowHeight);
            if(row>=0&&row<WindowRows&&row+a.first<count&&localY-row*RowHeight<CardHeight){
                a.cursor=a.first+row;ArchiveConfirm();
            }
        }
    }else if(key(EKeys::E)||key(EKeys::Enter))ArchiveConfirm();
    return true;
}

void AIsleHUD::DrawArchive(float W,float H,float S){
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    const auto& a=archive;
    const double cx=W*.5,cy=H*.5,x=cx-RowWidth*.5;
    const int count=a.items.Num();
    ui.Rect(0,0,W,H,C(.001f,.009f,.012f,.39f));
    ui.Art("Rest",cx-393,cy-315,786,630);
    ui.Art("Cloud",cx+81,cy-280,199,67,.62f);
    ui.Text(a.heading,cx,cy-268,42,ui.Paper,true);
    ui.Line(x+27,cy-191,RowWidth-54);ui.Gem(cx,cy-191,6);
    if(count>WindowRows)ui.Text(FString::Printf(TEXT("%d / %d"),a.cursor+1,count),cx+220,cy-243,17,ui.Gold,true);
    if(a.first>0)ui.Text(TEXT("↑"),x+RowWidth+19,cy-161,19,ui.Gold,true);
    const int titleIcons[]={5,4,3,10},restIcons[]={4,3,12,5,0,10};
    for(int row=0;row<WindowRows&&row+a.first<count;row++){
        const int i=a.first+row;
        const bool selected=i==a.cursor;
        const double y=cy+RowTop(count)+row*RowHeight;
        if(selected)ui.Art("Glow",x-21,y-15,RowWidth+42,84,.54f);
        ui.Art(selected?"Chosen":"Record",x,y,RowWidth,CardHeight);
        const int icon=a.page==EArchivePage::Main?(a.title?titleIcons[i]:restIcons[i]):
            a.page==EArchivePage::Load?(a.records.IsValidIndex(i)&&a.records[i].manual?3:12):i?3:10;
        ui.Icon(icon,x+26,y+15,24,selected?ui.Ink:ui.Gold);
        ui.Text(a.items[i],x+69,y+13,a.items[i].Len()>9?18:21,selected?ui.Ink:ui.Paper);
        ui.Text(a.details[i],x+250,y+15,17,selected?ui.Ink:ui.Paper);
    }
    if(a.first+WindowRows<count)ui.Text(TEXT("↓"),x+RowWidth+19,cy+139,19,ui.Gold,true);
    ui.Line(x+27,cy+195,RowWidth-54);
    ui.Text(a.note,cx,cy+208,19,ui.Gold,true);
    ui.Text(a.title&&a.page==EArchivePage::Main?TEXT("↑ ↓ 选择     E / Enter 确认     鼠标点选"):TEXT("↑ ↓ 选择     E / Enter 确认     Esc 返回"),cx,cy+248,17,ui.Paper,true);
}
