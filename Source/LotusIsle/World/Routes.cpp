#include "World/Routes.h"
#include "Garden.h"

namespace Isles {
using namespace Garden;
using Region=ERegion;

const TArray<FPortal>& Trails(){
    static const TArray<FPortal> roads={
        {Region::Home,Region::Town,Pier,TEXT("枕溪渡")},
        {Region::Town,Region::Home,River::Dock,TEXT("回乡船")},
        {Region::Home,Region::Egret,Pier,TEXT("西湖渡")},
        {Region::Egret,Region::Home,WestPier,TEXT("西湖渡")},
        {Region::Town,Region::Bamboo,River::At(17.47,24.34),TEXT("老树后的石阶")},
        {Region::Bamboo,Region::Town,At(Region::Bamboo,6,-22),TEXT("下山石阶")},
        {Region::Bamboo,Region::Flowers,At(Region::Bamboo,11,20),TEXT("花涧小径")},
        {Region::Flowers,Region::Bamboo,At(Region::Flowers,-14,-11),TEXT("竹篱外")},
        {Region::Flowers,Region::Stars,At(Region::Flowers,9,16),TEXT("流萤坡")},
        {Region::Stars,Region::Flowers,At(Region::Stars,0,-18),TEXT("山花渡")},
        {Region::Stars,Region::Frost,At(Region::Stars,-15,11),TEXT("雪线栈道")},
        {Region::Frost,Region::Stars,At(Region::Frost,8,-17),TEXT("望星坪")},
        {Region::Frost,Region::Temple,At(Region::Frost,-14,12),TEXT("松间古道")},
        {Region::Temple,Region::Frost,At(Region::Temple,12,13),TEXT("云梯")},
        {Region::Temple,Region::Egret,At(Region::Temple,0,-17),TEXT("放鹤渡")},
        {Region::Egret,Region::Temple,West+V(4.8,5.64,0),TEXT("北岸山船")},
        {Region::Egret,Region::Sea,WestPier,TEXT("南下海船")},
        {Region::Sea,Region::Egret,At(Region::Sea,-17,7),TEXT("白帆港")},
        {Region::Sea,Region::Home,At(Region::Sea,15.5,-6),TEXT("乘风埠")},
        {Region::Home,Region::Sea,Pier,TEXT("南潮船")},
        {Region::Bamboo,Region::Temple,At(Region::Bamboo,-13,19),TEXT("问钟岭")},
        {Region::Temple,Region::Bamboo,At(Region::Temple,15,-4),TEXT("山腰竹径")}
    };
    return roads;
}
const FPortal* Road(Region r,Region to){
    for(const auto& t:Trails())if(t.from==r&&t.to==to)return &t;
    return nullptr;
}
const FPortal* Nearby(Region r,V p){
    for(const auto& t:Trails()){
        // M and N still operate the two original crossings.
        if(!Wild(t.from)&&!Wild(t.to))continue;
        if(t.from==r&&gap(p,t.place)<(Wild(r)?2.65:3.06))return &t;
    }
    return nullptr;
}
V Landing(Region r){
    if(r==Region::Home)return V(0,-5.65,0);
    return Road(r,Next(r,-1))->place;
}
V Site(Region r,int i){
    static const V bamboo[]={{6,-16,0},{3.55,-9.05,0},{5.55,-4.39,0},{6.8,8,0},{6.8,4.7,0},{6.8,1.4,0},{-8.65,13.86,0}};
    static const V flowers[]={{-8,-6.6,0},{5.3,-5.7,0},{10.4,4.15,0},{.72,7.4,0}};
    static const V stars[]={{-2.42,-.65,0},{0,2.38,0},{2.42,-.65,0},{0,-.9,0}};
    static const V frost[]={{6,-12,0},{-2,-8,0},{-9,-2,0},{-6.6,6.8,0},{1.5,10,0}};
    static const V temple[]={{-10,-4,0},{0,6.2,0},{10,-4,0},{0,10.1,0}};
    static const V sea[]={{-14.6,1.,0},{-.3,-4.52,0},{15.4,.62,0},{1.3,4.14,0}};
    switch(r){
        case Region::Bamboo:return Origin(r)+bamboo[i];
        case Region::Flowers:return Origin(r)+flowers[i];
        case Region::Stars:return Origin(r)+stars[i];
        case Region::Frost:return Origin(r)+frost[i];
        case Region::Temple:return Origin(r)+temple[i];
        case Region::Sea:return Origin(r)+sea[i];
        default:return Landing(r);
    }
}
int SiteCount(Region r){return r==Region::Bamboo?7:r==Region::Frost?5:Wild(r)?4:0;}
V Outlook(Region r){
    switch(r){
        case Region::Bamboo:return At(r,3.35,2.4,2.4);
        case Region::Flowers:return At(r,.2,4,2.6);
        case Region::Stars:return At(r,1.8,2.54,1.7);
        case Region::Frost:return At(r,1.5,9,3.88);
        case Region::Temple:return At(r,0,4,4.12);
        case Region::Sea:return At(r,0,1.5,1.35);
        default:return Landing(r);
    }
}

double Stream(double y){return -1.1+1.45*sin(.217*y)+.53*cos(y*.12);}
static double Oval(V p,double x,double y,double a,double b){
    return sqrt(sq((p.X-x)/a)+sq((p.Y-y)/b));
}
static double Pond(Region r,V p){
    switch(r){
        case Region::Bamboo:return fabs(p.X-Stream(p.Y))/2.06;
        case Region::Flowers:return FMath::Min(Oval(p,-7.5,2.65,5.3,4.45),Oval(p,-12.35,5.,4.4,3.7));
        case Region::Stars:return Oval(p,0,0,15.8,13.35);
        case Region::Frost:return Oval(p,6.1,10,3.83,3.17);
        case Region::Temple:return Oval(p,-8.7,6.4,4.,3.72);
        default:return 10.;
    }
}
double Rim(Region r,V p){
    double d=0;
    switch(r){
        case Region::Bamboo:d=Oval(p,0,0,22,29);break;
        case Region::Flowers:d=Oval(p,0,0,23,22.6);break;
        case Region::Stars:d=Oval(p,0,0,24,22.7);break;
        case Region::Frost:d=Oval(p,0,0,23.4,23.6);break;
        case Region::Temple:d=Oval(p,0,0,22.3,22.1);break;
        case Region::Sea:d=FMath::Min3(Oval(p,-16,4,7.55,7.05),Oval(p,0,0,8.48,7.2),Oval(p,16,-3.2,7.92,7.4));break;
        default:break;
    }
    return d+.016*sin(p.X*1.28+p.Y*.66)+.026*cos(p.X*.91-.82*p.Y);
}
bool Deck(Region r,V q,double& z){
    if(r==Region::Bamboo){
        if((fabs(q.Y+9)<1.28||fabs(q.Y-10.)<1.28)&&fabs(q.X-Stream(q.Y))<4.85){
            z=1.04+.64*sat(1.-sq((q.X-Stream(q.Y))/4.85));return true;
        }
    }else if(r==Region::Stars){
        if(q.SizeSquared2D()<3.94*3.94||(fabs(q.X)<1.52&&q.Y>-16.17&&q.Y<0)){z=.93;return true;}
    }else if(r==Region::Sea){
        if((q.X>-12.72&&q.X<-4.63&&fabs(q.Y-2.29)<1.18)||(q.X>4.63&&q.X<12.72&&fabs(q.Y+1.75)<1.18)){
            z=.82+.36*sat(1-sq((fabs(q.X)-8.67)/4.05));return true;
        }
    }
    return false;
}
double Terrain(Region r,V q){
    const double x=q.X,y=q.Y,d=Rim(r,q);
    double h=.88+.058*cos(y*1.69-x)+.057*sin(x*1.12+y*.51);
    if(r==Region::Sea){
        double u=FMath::Min3(Oval(q,-16,4,6.04,5.64),Oval(q,0,0,6.78,5.76),Oval(q,16,-3.2,6.34,5.92));
        h=.19+.68*sat((1.15-u)*1.62)+.058*sin(x*1.16+y*.89);
    }
    if(r==Region::Bamboo)h+=1.24*FMath::SmoothStep(10.,18.,y)*FMath::SmoothStep(3.,10.,fabs(x-Stream(y)));
    if(r==Region::Flowers)h+=1.04*sat((x-6)*.123)+.48*sat((y-7)*.152);
    if(r==Region::Frost)h+=2.46*FMath::SmoothStep(-10.,9.,y)+.45*sq(sin(x*.29+.22*y));
    if(r==Region::Temple){
        // Three broad terraces and shallow central stairs.
        h=.81+.96*FMath::SmoothStep(-11.,-6.,y)+1.62*FMath::SmoothStep(.3,5.5,y)+.76*FMath::SmoothStep(6.9,9.8,y);
        if(fabs(x)<3.1)h=FMath::RoundToDouble(h/.155)*.155;
    }
    if(r!=Region::Sea){
        const double a=Pond(r,q);
        if(r==Region::Frost||r==Region::Temple){
            const double shelf=r==Region::Frost?3.22:3.09;
            h=FMath::Lerp(shelf-.58,h,FMath::SmoothStep(.77,1.13,a));
        }else h=FMath::Lerp(-1.52,h,FMath::SmoothStep(.61,1.19,a));
        h+=FMath::SmoothStep(.80,1.12,d)*(2.3+1.53*sq(sin(x*.32+y*.4)));
        if(r==Region::Bamboo&&a<1.42)h-=FMath::SmoothStep(.80,1.12,d)*(2.3+1.53*sq(sin(x*.32+y*.4)));
    }
    // Dip below the lake bed before the terrain grid ends so its edges
    // never draw dark rectangles in shallow water, even in overhead views.
    const double shore=FMath::Lerp(h,-1.42,FMath::SmoothStep(r==Region::Sea?.895:1.045,1.156,d));
    return FMath::Lerp(shore,-8.1,FMath::SmoothStep(1.132,1.234,d));
}
double Height(V p){
    Region r=Locate(p);V q=p-Origin(r);double z=0;
    return Deck(r,q,z)?z+.022:Terrain(r,q)+.079;
}
bool Walkable(V p){
    Region r=Locate(p);V q=p-Origin(r);double z=0;
    if(Deck(r,q,z))return true;
    if(Rim(r,q)>(r==Region::Sea?.88:.92)||Pond(r,q)<1.075)return false;
    if(r==Region::Bamboo){
        if((fabs(q.Y+9)<1.62||fabs(q.Y-10)<1.62)&&fabs(q.X-Stream(q.Y))<4.23)return false;
        if(gap(q,V(5.05,-.46,0))<1.38||(fabs(q.X-6.8)<.53&&q.Y>-.1&&q.Y<10.4))return false;
        if((fabs(q.X-12.1)<3.37&&fabs(q.Y-5.32)<2.74)||(fabs(q.X+8.65)<2.21&&fabs(q.Y-16.4)<1.92))return false;
    }
    if(r==Region::Flowers){
        for(int i=0;i<3;i++)if(gap(p,Site(r,i))<.79)return false;
        if(fabs(q.X-1.)<3.38&&fabs(q.Y-12.)<2.48)return false;
    }
    if(r==Region::Temple){
        if(fabs(q.X)<5.68&&fabs(q.Y-14.46)<3.18)return false;
        for(int i=0;i<3;i++)if(gap(p,Site(r,i))<.85)return false;
    }
    if(r==Region::Stars&&gap(q,V(9,15,0))<2.15)return false;
    if(r==Region::Sea&&gap(q,V(-1.7,2.9,0))<1.65)return false;
    if(r==Region::Frost&&fabs(q.X+11.8)<2.9&&fabs(q.Y-6.4)<2.12)return false;
    return true;
}
// A single layout drives clearings, worn paths and undergrowth exclusion.
double PathDistance(Region r,V q){
    double d=100.;
    auto road=[&](std::initializer_list<V> line){
        V a=*line.begin();
        for(V b:line){
            V v=b-a;
            if(!v.IsNearlyZero())d=FMath::Min(d,gap(q,a+v*sat(((q-a)|v)/v.SizeSquared())));
            a=b;
        }
    };
    switch(r){
        case Region::Bamboo:
            road({{6,-22,0},{6,-16,0},{3.55,-9,0},{5.55,-4.39,0},{3.05,-1.5,0},{4.95,3,0},{5.38,8.35,0},{5.2,10,0},{10,14,0},{11,20,0}});
            road({{4,-9,0},{-10,-9,0},{-8,-1,0},{-6.6,5,0},{-6,10,0},{-8.7,13.85,0},{-12,14,0},{-13,19,0}});
            road({{-6,10,0},{6,10,0},{9,8,0},{10.4,1,0},{8,-2,0},{5.55,-4.39,0}});break;
        case Region::Flowers:
            road({{-14,-11,0},{-8,-6.6,0},{0,-3,0},{5.3,-5.7,0},{11,-2,0},{10.4,4.15,0},{8,9,0},{9,16,0}});
            road({{0,-3,0},{1.25,2,0},{.72,7.4,0},{4,7,0},{8,9,0}});break;
        case Region::Stars:return FMath::Min(fabs(Pond(r,q)-1.23)*13.,q.Y<0?fabs(q.X):100.);
        case Region::Frost:
            road({{8,-17,0},{6,-12,0},{-2,-8,0},{-9,-2,0},{-6.6,6.8,0},{-4.6,9.35,0},{1.5,10,0}});
            road({{1.5,10,0},{-6,13,0},{-14,12,0}});break;
        case Region::Temple:
            road({{0,-17,0},{0,10,0},{9,10,0},{12,13,0}});
            road({{-10,-4,0},{15,-4,0}});
            road({{-10,-4,0},{-6,1,0},{0,6.2,0},{8,3,0},{10,-4,0}});break;
        case Region::Sea:road({{-17,7,0},{-14.6,1,0},{0,2.29,0},{0,-1.75,0},{13,-1.75,0},{15.5,-6,0}});break;
        default:break;
    }
    return d;
}
}
