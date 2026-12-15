#include "World/LandscapeArt.h"

namespace Isles {
using namespace Garden;
namespace {
const C Cedar=ink(0x794127),Gold=ink(0xe4ac54),Ash=ink(0xbcb8a2),Dark=ink(0x394659),Red=ink(0xab3e25);
}
void FScene::Lamp(V center,double s,C tint){
    lamps.ball(center,V(.243,.243,.314)*s,tint,12);
    for(int i:{-1,1})timber.tube(center+Z(.27*i*s),center+Z(.34*i*s),.148*s,.144*s,Cedar);
    timber.tube(center-Z(.33*s),center-Z(.65*s),.027*s,.068*s,Red);
    timber.tube(center+Z(.336*s),center+Z(.68*s),.022*s,.017*s,Gold);
    for(int i=0;i<8;i++){
        V offset=R(i*PI*.25,.251*s);
        for(int k:{-1,1})timber.tube(center+offset,center+offset*.47+Z(k*.3*s),.01*s,.008*s,Cedar,4);
    }
}
void FScene::PillarLamp(V p,double s){
    auto drum=[&](double low,double high,double a,double b,C c){
        stone.tube(p+Z(low*s),p+Z(high*s),a*s,b*s,c,6);
    };
    drum(-.26,.14,.39,.37,Ash);drum(.13,.24,.33,.26,Ash);
    drum(.18,.76,.18,.17,Ash);drum(.75,.89,.26,.37,Ash);drum(.89,.95,.39,.36,Dark);
    lamps.tube(p+Z(.95*s),p+Z(1.37*s),.249*s,.243*s,ink(0xffbd58),6);
    for(int j=0;j<6;j++){
        V q=p+R(j*PI/3,.26*s);
        timber.tube(q+Z(.94*s),q+Z(1.38*s),.036*s,.037*s,Cedar,5);
    }
    drum(1.36,1.42,.48,.46,Dark);drum(1.42,1.67,.46,.12,Dark);drum(1.66,1.83,.13,.04,Ash);
    if(lightPoints.Num()<17)lightPoints.Add(p+Z(1.24*s));
}
void FScene::Roof(V p,double x,double y,double h,bool gold){
    // A hipped roof with a narrow ridge and flaring corner hips. Each pitch
    // has curved tile courses, end caps and a second painted fascia beneath.
    const C slate=gold?ink(0x486365):ink(0x445367),lip=gold?Gold:ink(0x7b8c91);
    const double ridge=FMath::Max(.19,x-.87*y);
    for(int i=0;i<4;i++){
        const V dir=R(i*PI/2),side=R((i+1)*PI/2);
        const bool gable=i%2==0;
        const double len=gable?x:y,w=gable?y:x;
        auto v=[&](double u,double d){
            const double s=FMath::Lerp(gable?ridge:0.,len,d);
            double rim=h*(sq(1.-d)*.59+.41*(1.-d)+.215*sq(d)*pow(fabs(u),5));
            return p+dir*s+side*(u*FMath::Lerp(gable?0.:ridge,w,d))+Z(rim);
        };
        int count=FMath::CeilToInt(w*8.);
        for(int k=0;k<count;k++){
            double a=2.*k/count-1,b=2.*(k+1)/count-1;
            for(int j=0;j<6;j++){
                double t=j/6.,z=(j+1)/6.;
                tile.face(v(a,t),v(a,z),v(b,z),v(b,t),tint(slate,.92+.062*(k%3)));
                tile.tube(v(a,t)+Z(.021),v(a,z)+Z(.021),.043,.059,lip,5);
            }
            V l=v(a,1.),r=v(b,1.);
            tile.tube(l-dir*.13,l+dir*.081,.083,.081,slate,7);
            tile.tube(l+dir*.081,l+dir*.098,.056,.058,lip,7);
            timber.face(l-Z(.193),r-Z(.193),r,l,gold?Red:Cedar);
            timber.tube(l-Z(.171),r-Z(.171),.026,.026,lip,4);
        }
        for(int j=0;j<9;j++)tile.tube(v(-1.,j/9.)+Z(.08),v(-1.,(j+1)/9.)+Z(.08),.109,.105,lip,7);
        V tip=v(-1,1.),d=(tip-p).GetSafeNormal2D();
        tile.tube(tip,tip+d*.35+Z(.33),.134,.087,slate);
        tile.tube(tip+d*.35+Z(.33),tip+d*.34+Z(.51),.087,.018,lip);
        if(gold)Lamp(tip-Z(.674),.8);
    }
    tile.tube(p+V(-ridge-.28,0,h),p+V(ridge+.28,0,h),.14,.14,slate,9);
    for(int i:{-1,1}){
        V a=p+V((ridge+.28)*i,0,h);
        tile.tube(a-Z(.1),a+Z(.32),.153,.122,lip,7);
        tile.ball(a+Z(.358),V(.114),Gold,8);
    }
}
void FScene::House(V p,double x,double y,double h,C tint,int style){
    bool abbey=style==2;
    const C trim=abbey?Red:Cedar;
    stone.box(p-Z(.315),V(x+.42,y+.46,.37),Ash);
    stone.box(p+Z(.096),V(x+.33,y+.37,.071),ink(0xd3cbb3));
    wall.box(p+Z(.5*h),V(x-.14,y-.16,.5*h),tint);
    int bays=abbey?5:3;
    for(int j=0;j<=bays;j++){
        for(int side:{1,-1}){
            V a=p+V(-x+2*x*j/bays,side*y,0);
            stone.tube(a,a+Z(.36),.215,.19,Ash);
            timber.tube(a+Z(.3),a+Z(h+.09),.136,.117,trim,10);
            for(double u:{.38,h-.63,h-.32}){
                timber.tube(a+Z(u),a+Z(u+.062),.146,.146,Gold);
            }
            for(int k:{-1,1}){
                timber.tube(a+Z(h-.76),a+Z(h-.31)+V(k*.46,0,0),.06,.079,trim,6);
            }
        }
    }
    for(int i=0;i<bays;i++){
        double w=x/bays-.23;
        V a=p+V(-x+x*(2*i+1)/bays,-y+.13,.33);
        double length=(h-1.24)*.47;
        timber.box(a+Z(length),V(w+.09,.099,length+.1),trim);
        if(i==bays/2){
            for(int k:{-1,1}){
                timber.box(a+V(k*w*.5,-.09,length),V(w*.47,.04,length-.072),style==1?ink(0x4b755f):Red);
                timber.tube(a+V(k*.152,-.15,length),a+V(k*.152,-.255,length),.074,.074,Gold);
                for(int j=0;j<10;j++){
                    V center=a+V(k*.152,-.24,length-.092);
                    auto ring=[&](int v){return center+V(.121*cos(v*PI*.2),0,.121*sin(v*PI*.2));};
                    earth.tube(ring(j),ring(j+1),.016,.016,Gold,5);
                }
            }
        }else{
            V s=a+V(0,-.12,length*1.25);
            (abbey?lamps:wall).box(s,V(w-.071,.026,length*.67),abbey?ink(0xe69a4a):ink(0xe0bb7f));
            for(int k=-3;k<=3;k++)
                timber.box(s+V(w*k*.28,-.048,0),V(.023,.025,length*.693),trim);
            for(int k=-2;k<=2;k++)
                timber.box(s+V(0,-.052,k*length*.28),V(w,.025,.024),trim);
        }
        if(i!=bays/2)Lamp(a+V(0,-.62,h-1.21),abbey?1.13:.83,style==1?ink(0xffb45b):ink(0xff5729));
    }
    for(int k:{-1,1}){
        timber.box(p+V(0,k*y,h-.32),V(x+.24,.169,.18),trim);
        timber.box(p+V(0,k*y,h-.22),V(x+.28,.19,.027),Gold);
        timber.box(p+V(k*x,0,h-.32),V(.17,y+.24,.178),trim);
        timber.box(p+V(k*x,0,.37),V(.125,y,.18),trim);
    }
    timber.box(p+V(0,-y-.22,h-.52),V(1.11,.072,.34),Gold);
    timber.box(p+V(0,-y-.31,h-.52),V(1.04,.032,.29),ink(0x254344));
    for(int j=-1;j<=1;j++){
        V a=p+V(j*.54,-y-.366,h-.53);
        for(int k=0;k<5;k++)earth.ball(a+V(.088*cos(k*1.257),0,.09*sin(k*1.257)),V(.043,.023,.071),Gold,6);
    }
    Roof(p+Z(h),x+.92,y+.95,h*.47,abbey);
    if(abbey){
        V high=p+Z(h+.98);
        timber.box(high+Z(.46),V(x*.67,y*.61,.6),Red);
        for(int j=-4;j<=4;j++)lamps.box(high+V(.132*x*j,-y*.62,.59),V(x*.047,.031,.32),ink(0xffb456));
        Roof(high+Z(1.21),x*.84,y*.92,h*.52,true);
    }
}
void FScene::Bridge(double y,bool bamboo){
    double len=bamboo?4.85:4.045;
    double x=bamboo?Stream(y):(y>0?-8.675:8.675);
    auto at=[&](double u,double v){
        return At(region,x+u*len,y+v,(bamboo?1.04:.82)+(bamboo?.64:.36)*sat(1.-sq(u)));
    };
    int count=bamboo?29:24;
    for(int j=0;j<count;j++){
        double a=2.*j/count-1,b=2.*(j+1)/count-1;
        C c=tint(ink(bamboo?0xbe8846:0x97683c),.83+.18*sq(sin(j*3.97)));
        timber.face(at(a,-1.29),at(b,-1.29),at(b,1.29),at(a,1.29),c);
        timber.tube(at(a,-1.29),at(a,1.29),.021,.021,Cedar,5);
        for(int k:{-1,1}){
            V u=at(a,k*1.31),v=at(b,k*1.31);
            timber.tube(u-Z(.082),v-Z(.082),.128,.128,Cedar);
            timber.tube(u+Z(.62),v+Z(.62),.056,.056,c,6);
            timber.tube(u+Z(.35),v+Z(.35),.029,.029,c,5);
            if(j%4==0||j==count-1){
                timber.tube(u-Z(2.),u+Z(.84),.081,.072,Cedar,8);
                timber.tube(u+Z(.73),u+Z(.79),.08,.084,Gold,8);
                if(j==0||j==count-1){
                    timber.tube(u+Z(.7),u+Z(1.28),.052,.056,Cedar);
                    lamps.ball(u+Z(1.29),V(.151,.151,.22),ink(0xffa245),10);
                }
            }
        }
    }
}
void FScene::Beacon(V base,double w,double h){
    stone.tube(base-Z(.34),base+Z(h*.84),w,w*.7,Ash,8);
    for(int j=0;j<4;j++){
        double f=j*.22;
        stone.tube(base+Z(h*f),base+Z(h*f+.12),w*(1.08-.32*f),w*(1.09-.32*f),Dark,8);
        if(j){
            V slit=base+V(0,-w*(.99-.33*f),h*f-.45);
            wall.box(slit,V(.16,.047,.26),ink(0x182e36));
        }
    }
    V p=base+Z(.836*h);
    stone.tube(p,p+Z(.18),1.05*w,w*1.13,Dark,8);
    lamps.tube(p+Z(.23),p+Z(.27*h),w*.58,w*.58,ink(0xffbd5a),12);
    for(int i=0;i<8;i++){
        V q=p+R(i*PI*.25,w*.75);
        timber.tube(q,q+Z(h*.295),.081,.072,Red);
    }
    Roof(p+Z(h*.28),1.1*w,1.1*w,.98*w,true);
    lightPoints.Add(p+Z(.16*h));
}
}
