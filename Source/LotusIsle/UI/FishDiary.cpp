#include "UI/CanvasTools.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "Life/Angling.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"

void AIsleHUD::FishDiary(float width,float height,float scale){
    using namespace Garden;
    const auto& book=*countryside->Album;
    const double x=(width-1098.)*.5,y=(height-629.)*.5;
    C paper=ink(0xfff0cf),gold=ink(0xf7bf67),green=ink(0x87d0bb),inkwell(.008f,.035f,.039f,1.f);
    auto box=[&](double u,double v,double dx,double dy,C color){DrawRect(color,(x+u)*scale,(y+v)*scale,dx*scale,dy*scale);};
    auto line=[&](double u,double v,double a,double b,C color,double stroke=1.){
        DrawLine((x+u)*scale,(y+v)*scale,(x+a)*scale,(y+b)*scale,color,stroke*scale);
    };
    auto write=[&](FString s,double u,double v,int size,C color){
        FSlateFontInfo style(font,FMath::Max(10,FMath::RoundToInt(size*.77*scale)));
        FCanvasTextItem item(FVector2D((x+u)*scale,(y+v)*scale),FText::FromString(s),style,color);
        item.Font=canvasFont;Canvas->DrawItem(item);
    };
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,scale};
    ui.Text(FString::Printf(TEXT("鱼谱   %d / %d 种     ·     鱼篓  %d"),FMath::CountBits(uint32(book.Species)),Angling::Count,fishBag),width*.5,y+79,19,gold,true);
    for(int i=0;i<Angling::Count;++i){
        const bool known=(book.Species&(1<<i))!=0;
        const auto& fish=Angling::Diary[i];
        double u=40+(i%3)*343,v=119+(i/3)*147;
        ui.Art("Toast",x+u,y+v,332,137,known?.94f:.62f);
        C dye=known?ink(fish.Color):C(.073f,.157f,.152f);
        // Ink silhouettes with a different body depth, fin fringe and scale rows.
        double ox=u+20,oy=v+50,h=10.7+2.71*(i%4);
        for(int k=0;k<=63;k+=2){
            double s=k/63.,d=h*sqrt(sat(1.-sq(2.*s-1.)))*(1.43-.85*s)+.65;
            double y0=oy+.107*k-1.5*sin(s*3.14);
            line(ox+k,y0-d,ox+k,y0,tint(dye,.77-.19*cos(s*2.4)),2.38);
            line(ox+k,y0,ox+k,y0+d,dye,2.38);
            if(k>13&&k<41&&k%4==0)line(ox+k,y0-d+1,ox+k+6,y0-d-5.6*s,tint(dye,.64),2.);
        }
        for(int k=-7;k<=7;k++){
            double dy=k*2.28;
            line(ox+57,oy+5+k*.67,ox+70+fabs(dy)*.92,oy+5+dy,tint(dye,.89-.023*fabs(dy)),2.);
        }
        if(known){
            for(int k=0;k<4;k++)for(int j=0;j<3;j++)box(ox+22+k*7+j%2*4,oy-4+j*4,2.3,1.7,paper);
            box(ox+6,oy-3,4.4,4.4,inkwell);box(ox+7,oy-3,1.4,1.4,paper);
        }
        write(known?fish.Fish:TEXT("待遇"),u+132,v+15,24,known?paper:tint(green,.74));
        write(fish.Habitat,u+132,v+54,17,green);
        write(known?fish.Observation:TEXT("水边停步，听一听鱼漂。"),u+17,v+96,16,known?paper:tint(paper,.58));
    }

    write(TEXT("合书后在水边按 E 抛竿   ·   按住与松开 E 控线   ·   Esc 收竿"),14,603,17,gold);
}
