#pragma once
#include "Garden.h"
#include "Life/Angling.h"

namespace Angling {
inline void FishShape(Garden::Form& f,FVector p,double a,double length,int color,double t){
    using namespace Garden;
    const V along=R(a),side=R(a+PI*.5);
    const C skin=ink(color);
    f.ball(p,V(length*.50,length*.14,length*.19),skin,20,0,a);
    f.ball(p+along*length*.31,V(length*.2,length*.125,length*.15),tint(skin,1.1),16,0,a);
    V tail=p-along*length*.47;
    V end=tail-along*length*.25+side*(length*.09*sin(t*9.));
    f.face(tail,end+Z(length*.23),end-along*length*.05,end-Z(length*.23),tint(skin,.76));
    f.face(p+Z(length*.12)-along*length*.19,p+Z(length*.34)-along*length*.13,p+along*length*.15+Z(length*.15),p+Z(length*.1),tint(skin,.72));
    for(int s:{-1,1}){
        const V eye=p+along*length*.35+side*(s*length*.114)+Z(length*.046);
        f.ball(eye,V(length*.032),ink(0x252e2b),10);
        f.ball(eye+Z(length*.014)+along*length*.012,V(length*.009),ink(0xe9f1d5),8);
        V fin=p+side*(s*length*.09);
        f.face(fin,fin-along*length*.10+side*(s*length*.22)-Z(length*.04),fin+along*length*.10,fin+Z(length*.04),tint(skin,.84));
        f.tube(p+along*length*.21+side*(s*length*.13)-Z(length*.07),p+along*length*.22+side*(s*length*.14)+Z(length*.06),length*.008,length*.006,tint(skin,.63),5);
    }
}
inline void Tackle(Garden::Form& f,FVector hand,FVector player,double direction,double time,double cast,double bite,int species,const FFight& fight){
    using namespace Garden;
    const V forward=R(PI*.5-direction),right=R(-direction);
    const double casting=cast<.72?sin(PI*sat(cast/.72)):0.;
    const double pulling=fight.Phase==EPhase::Fighting?fight.Tension:0.;
    const V base=hand-forward*.22-Z(.03);
    const V end=hand+forward*(1.95-.9*casting-.32*pulling)+right*.51+Z(.83+.7*casting+.2*pulling);
    V last=base;
    for(int i=1;i<=18;i++){
        double u=i/18.;V p=FMath::Lerp(base,end,u)-Z(.22*pulling*sin(PI*u));
        f.tube(last,p,FMath::Lerp(.038,.011,(i-1)/18.),FMath::Lerp(.038,.011,u),ink(i%6?0xb88a4d:0x5c4230),10);last=p;
    }
    V bob=player+forward*3.66+right*.76;
    bob.Z=cast>=bite?-.04+.07*sin(time*22.):.105+.027*sin(time*3.);
    const double reach=sat(cast/.6);bob=FMath::Lerp(end,bob,reach)+Z(sin(PI*reach)*1.15);
    V hooked=bob+right*(.7*sin(time*4.)+1.5*(1.-fight.Progress))-.25*forward;
    hooked.Z=-.17-.08*sin(time*2.7);
    if(fight.Phase==EPhase::Landing){
        const double u=sat(1.-fight.ResultTime/1.3);
        hooked=FMath::Lerp(bob,hand+Z(.1),u)+Z(1.4*sin(PI*u));
        bob=hooked+Z(.16);
    }
    V lineEnd=fight.Phase==EPhase::Fighting||fight.Phase==EPhase::Landing?hooked:bob;
    last=end;
    for(int i=1;i<=12;i++){
        double u=i/12.;V p=FMath::Lerp(end,lineEnd,u)-Z((1.-pulling)*.33*sin(PI*u));
        f.tube(last,p,.005,.005,ink(0xe4e5ca),4);last=p;
    }
    f.ball(bob,V(.052,.052,.105),ink(0xbd4d32),14);
    f.tube(bob+Z(.04),bob+Z(.15),.023,.014,ink(0xffedd0),8);
    if(species>=0&&species<Count){
        if(fight.Phase==EPhase::Fighting||fight.Phase==EPhase::Landing)
            FishShape(f,hooked,direction+sin(time*8.)*.6,.59,Diary[species].Color,time);
        else if(fight.Phase==EPhase::Escaped){
            const double u=sat(1.-fight.ResultTime/1.2);
            const V away=(forward+right*.55).GetSafeNormal();
            V fish=(fight.Time>0.?hooked:bob)+away*(3.25*u)+right*(.12*sin(14.*u));
            fish.Z=-.16+.17*sin(PI*u)-.94*u*u*u;
            FishShape(f,fish,atan2(away.Y,away.X)+.28*sin(14.*u),.59,Diary[species].Color,time*1.65);
        }else if(cast>.65){
            for(int i=0;i<3;i++){
                const double u=time*(.8+i*.09)+i*2.1;
                V fish=bob+right*(.52*cos(u)+i*.22)+forward*(.7*sin(u)+.4);
                fish.Z=-.20-.05*i;
                FishShape(f,fish,atan2(forward.Y*cos(u)-right.Y*sin(u),forward.X*cos(u)-right.X*sin(u)),.43+i*.045,Diary[species].Color,time+i);
            }
        }
    }
}
}
