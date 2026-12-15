#pragma once
#include "Isle.h"
#include "Garden.h"
#include "Engine/Texture2D.h"
#include "GameFramework/HUD.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"

struct FIsleCanvas {
    AIsleHUD& Hud;UCanvas& Canvas;TSharedPtr<const FCompositeFont> Font;UFont* EngineFont;float S;
    FLinearColor Paper=Garden::ink(0xffedbf),Gold=Garden::ink(0xffb649),Deep=FLinearColor(.008f,.031f,.032f,.96f);
    FLinearColor Ink=FLinearColor(.032f,.018f,.007f,1.f),Mint=Garden::ink(0x78c1a9);
    void Rect(double x,double y,double w,double h,FLinearColor c){Hud.DrawRect(c,x*S,y*S,w*S,h*S);}
    void Text(FString value,double x,double y,int size,FLinearColor color,bool center=false){
        FSlateFontInfo info(Font,FMath::Max(9,FMath::RoundToInt(size*S*.77)));
        FCanvasTextItem item(FVector2D(x*S,y*S),FText::FromString(value),info,color);
        item.Font=EngineFont;item.bCentreX=center;
        if(color.R>.1f)item.EnableShadow(FLinearColor(0,0,0,.8f),FVector2D(S,S));
        Canvas.DrawItem(item);
    }
    void Line(double x,double y,double w){Rect(x,y,w,1,Gold.CopyWithNewOpacity(.5f));}
    void Art(FName name,double x,double y,double w,double h,float alpha=1.f){
        if(auto* texture=Hud.jade.FindRef(name).Get())
            Hud.DrawTexture(texture,x*S,y*S,w*S,h*S,0,0,1,1,FLinearColor(1,1,1,alpha));
    }
    void Icon(int n,double x,double y,double size,FLinearColor color){
        if(auto* texture=Hud.jade.FindRef("Glyphs").Get())
            Hud.DrawTexture(texture,x*S,y*S,size*S,size*S,n/20.f,0,.05f,1,color);
    }
    void Key(FString key,double x,double y,double width=29){
        Art("Key",x,y,width,28);Text(key,x+width*.5,y+3,16,Paper,true);
    }
    void Gem(double x,double y,double r){
        for(int i:{-1,1})for(int j:{-1,1})Hud.DrawLine((x+i*r)*S,y*S,x*S,(y+j*r)*S,Gold,S*1.45);
        Rect(x-1.4,y-1.4,2.8,2.8,Gold);
    }
    void Label(FString title,double x,double y,double width){
        Gem(x,y+14,7);Text(title,x+17,y,22,Gold);
        double start=37+title.Len()*23;
        if(width>start)Line(x+start,y+15,width-start);
    }
};
