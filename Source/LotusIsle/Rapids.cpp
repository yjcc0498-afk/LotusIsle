#include "Garden.h"

namespace Garden {
namespace {
const V PoolCentre=West+V(-7.2,2.42,.504);
const V Impact=PoolCentre+V(-.12,.33,.018);

struct Jet {
    double x,lip,head,thickness,reach,fan,side;
};
// Streamwise time is stored on vertices so advection follows the curvature.
void Pour(Form& f,Jet j,double seed,int cols){
    int start=f.points.Num();
    constexpr int steps=40;
    for(int row=0;row<=steps;row++){
        const double t=row/double(steps);
        for(int i=0;i<=cols;i++){
            const double u=i/double(cols),edge=u*2.-1.;
            double theta=seed*21+u*9;
            double x=j.x+edge*j.thickness*(1.-.19*sin(PI*t)+j.fan*t*t)
                +j.side*t+.031*sin(theta+.71*t)+.052*t*sin(12*t+seed*36);
            double y=j.lip-j.reach*t+.031*cos(1.6*theta)+.12*edge*cos(theta*.47)*t;
            double h=j.head+.025*sin(theta*1.34);
            double z=h-(h-.381)*t*t;
            f.vert(West+V(x,y,z),V(0,-1,.21),C(u,t,seed));
            if(i>0&&row>0){
                int k=start+row*(cols+1)+i;
                f.tri(k-cols-2,k-1,k);
                f.tri(k-cols-2,k,k-cols-1);
            }
        }
    }
}
}
void BuildCascade(Form& pool,Form& water,Form& leaves,
                  TFunctionRef<void(FString,FString,V,V,double,double)> plant){
    FRandomStream rng(9078);
    auto r=[&](double lo,double hi){return rng.FRandRange(lo,hi);};
    auto moss=[&](V at,double scale){
        plant(TEXT("Fern")+FString::FromInt(rng.RandRange(0,2)),TEXT("Fern"),
              West+at,V(scale),r(-175,175),r(-9,9));
    };
    auto ledge=[&](V p,V size,double yaw,int id){
        plant(TEXT("Schist")+FString::FromInt(id%4),TEXT("Schist"),West+p,size,yaw,r(-8,8));
    };
    // Stone shelves flank the spillway. Keep a lower notch at the lip.
    for(int level=0;level<4;level++){
        for(int i=-2;i<=2;i++){
            double x=-7.3+1.49*i+r(-.28,.28);
            double y=5.38+.16*level+r(-.18,.18)-.65*(abs(i)==2);
            double h=.63+level*1.19+r(-.21,.16);
            plant(TEXT("Crag")+FString::FromInt((level*3+i+2)%4),TEXT("Crag"),
                 West+V(x,y,h),V(1.06,1.09,r(1.21,1.67)),r(-50,35),r(-11,11));
        }
    }
    ledge(V(-7.4,4.94,4.38),V(2.,1.1,1.11),4,2);
    ledge(V(-7.32,5.82,4.75),V(1.77,1.25,1.27),8,0);
    for(int side:{-1,1}){
        for(int i=0;i<7;i++){
            double h=.73+i*.685;
            V p(-7.34+side*(1.87+.27*sin(i*2.2+side)),4.01+h*.114,h);
            ledge(p,V(r(.74,1.14),r(.93,1.36),r(.99,1.68)),side*r(0,48),i);
            moss(p+V(.14*side,-.35,.41),r(.52,1.14));
            if(i%2==1)moss(p+V(-.33*side,-.38,.21),r(.39,.81));
        }
        ledge(V(-7.36+side*1.62,4.01,1.02),V(.89,.86,1.09),side*39,3);
    }
    // A single shallow surface with a scalloped perimeter avoids double refraction.
    int mid=pool.vert(PoolCentre,Z(1),C::White);
    for(int i=0;i<=100;i++){
        double a=i*2.*PI/100.,d=1.05+.021*sin(7*a)+.017*cos(13*a);
        int edge=pool.vert(PoolCentre+V(2.51*d*cos(a),2.26*d*sin(a),0),Z(1),C::White);
        if(i)pool.tri(mid,edge-1,edge);
    }
    // Flat submerged stones give the translucent pool a physical bed and depth cues.
    // A separate seed preserves the established rocks, fern placements and spillway.
    FRandomStream pebbles(12273);
    for(int i=0;i<26;i++){
        const double a=i*2.39996,d=.36+.49*pebbles.FRand();
        const V p=PoolCentre+V(2.18*d*cos(a),1.93*d*sin(a),-.34-.045*pebbles.FRand());
        const double size=.10+.13*pebbles.FRand();
        plant(TEXT("Schist")+FString::FromInt(i%4),TEXT("Schist"),p,
              V(size*1.16,size*.89,size*.31),pebbles.FRandRange(-180,180),0.);
    }
    for(int k=0;k<40;k++){
        double a=k*2.*PI/40;
        V b=V(-7.2+2.58*cos(a),2.42+2.29*sin(a),r(.32,.45));
        double s=r(.31,.67);
        if(a<.66||a>5.35)s*=.68;
        ledge(b,V(s*1.21,s*.88,s),r(-170,170),k);
        if(k%3==1)moss(b+Z(.23),s);
        if(k%4==2)Flower(leaves,West+b+Z(.24),.26,ink(0xded8ff));
    }
    for(int k=0;k<21;k++){
        double x=r(-10.2,-4.68);
        if(fabs(x+7.33)<1.17)continue;
        moss(V(x,r(4.98,5.36),r(4.95,5.33)),r(.71,1.26));
    }
    // Wide aerated core, subsidiary flows, and thin ribbons splitting at the sides.
    Pour(water,{-7.31,5.32,5.11,1.29,2.32,.18,-.045},.06,54);
    Pour(water,{-7.77,5.02,5.07,.61,2.45,.26,-.098},.24,31);
    Pour(water,{-6.61,5.09,5.04,.45,2.41,.31,.09},.39,26);
    Pour(water,{-7.28,5.14,5.08,.28,2.43,.27,-.05},.52,18);
    for(int i=0;i<19;i++){
        double x=r(-1.31,1.29);
        Pour(water,{-7.33+x,r(4.93,5.12),r(4.98,5.09),r(.025,.081),r(2.18,2.66),.62,x*.17},.68+.016*i,6);
    }
    for(int s:{-1,1})for(int i=0;i<4;i++)
        Pour(water,{-7.35+s*(1.23+i*.068),4.04,3.59-.05*i,.083,1.08,.55,.12*s},.89+.022*i,6);
}

void Spray(Form& f,double seconds,double yaw,double tilt){
    const V right=R(-yaw),up=Z(cos(tilt))+R(PI/2-yaw,sin(tilt));
    const V normal=(right^up).GetSafeNormal();
    auto soft=[&](V p,V a,V b,double opacity){
        int k=f.vert(p-a-b,normal,C(0,0,opacity));
        f.vert(p+a-b,normal,C(1,0,opacity));f.vert(p+a+b,normal,C(1,1,opacity));
        f.vert(p-a+b,normal,C(0,1,opacity));f.tri(k,k+1,k+2);f.tri(k,k+2,k+3);
    };
    FRandomStream rng(33177);
    auto r=[&](double lo,double hi){return rng.FRandRange(lo,hi);};
    for(int i=0;i<124;i++){
        double t=fmod(seconds*r(.43,1.04)+r(0,1),1.),x=r(-1.51,1.51);
        V p=Impact+V(x+t*(.21*x+.27*sin(i+2*t)),r(-.54,.39)-.71*t,.063+t*r(.32,1.22));
        double size=r(.24,.64)*(.61+t*.79);
        soft(p,right*size,up*(size*.8),.185*pow(sin(t*PI),.78));
    }
    for(int i=0;i<385;i++){
        double v=r(1.05,4.21),duration=2*v/9.81;
        double t=fmod(seconds+r(0,1),duration),a=r(-PI,.14);
        V p=Impact+V(r(-1.33,1.32),r(-.4,.35),.027)+R(a,r(.51,2.36)*t)+Z(t*(v-4.905*t));
        double radius=r(.007,.022);
        soft(p,right*radius,up*(radius*(1.+.48*fabs(v-9.81*t))),.89*sin(PI*t/duration));
    }
}
}
