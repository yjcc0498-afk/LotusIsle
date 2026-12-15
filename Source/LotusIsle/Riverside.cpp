#include "Riverside.h"

namespace River {
using namespace Garden;
namespace {
const C Ash=ink(0xb9b5a5),Slate=ink(0x50606c),Wood=ink(0x72432e),Honey=ink(0xb17036);
const C White=ink(0xfff3d3),Lacquer=ink(0x9b3d28),Indigo=ink(0x234f91),Glaze=ink(0x87b9a5);

void Lamp(Form& f,Form& lamps,V p,double s){
    f.tube(p+Z(.26*s),p+Z(.78*s),.018,.016,Wood);
    lamps.ball(p,V(.234,.234,.33)*s,ink(0xff792f),14);
    for(int j:{-1,1})f.tube(p+Z(.283*j*s),p+Z(.35*j*s),.146*s,.146*s,Honey,10);
    for(int k=0;k<8;k++){
        V d=R(k*PI/4,.243*s);
        f.tube(p+d,p+Z(.288*s)+d*.53,.011,.009,Lacquer,4);
        f.tube(p+d,p-Z(.288*s)+d*.53,.011,.009,Lacquer,4);
    }
    f.tube(p-Z(.29*s),p-Z(.77*s),.021*s,.075*s,Lacquer);
}
void Ceramic(Form& pots,V p,double s,C color){
    pots.tube(p,p+Z(.33*s),.23*s,.38*s,color,16);
    pots.tube(p+Z(.33*s),p+Z(.56*s),.38*s,.28*s,color,16);
    pots.tube(p+Z(.56*s),p+Z(.61*s),.32*s,.32*s,color,16);
    pots.tube(p+Z(.61*s),p+Z(.615*s),.28*s,.28*s,ink(0x342922),16);
}
void PrintCloth(Form& f,V p,double w,double h,int seed){
    auto point=[&](double u,double v){
        return p+V((.025+.056*v)*sin(u*29.+seed)+.15*v*v,(u-.5)*w,-h*v+.034*sin(9.*u)*v);
    };
    for(int i=0;i<30;i++)for(int j=0;j<12;j++){
        double u=i/30.,v=j/12.;
        C c=(i==1||i==28||j==10)?ink(0xb8dfec):tint(seed%2?Indigo:ink(0x396d9d),.91+.12*sin(29*u+seed));
        f.face(point(u,v),point(u+1./30,v),point(u+1./30,v+1./12),point(u,v+1./12),c);
    }
    for(int i=0;i<3;i++)for(int j=0;j<3;j++){
        V q=point(.22+i*.28,.18+.258*j)+V(.014,0,0);
        for(int k=0;k<5;k++){
            double a=k*1.257+i+j;
            f.ball(q+V(0,cos(a),sin(a))*.065,V(.011,.037,.038),ink(0xe0efdd),6);
        }
    }
}
}
void Umbrella(Form& paper,Form& poles,V base,double r,double tilt,C color){
    V up(sin(tilt),0,cos(tilt)),across(cos(tilt),0,-sin(tilt));
    V peak=base+up*(r*1.74);
    poles.tube(base,peak+up*.065,.026,.026,Honey,8);
    auto point=[&](int i,double s){double a=i*PI/12;return peak+(across*cos(a)+V(0,sin(a),0))*(r*s)-up*(r*(.13*s+.31*s*s));};
    constexpr double rings[]={0.,.16,.34,.56,.74,.82,.847,.935,.96,1.};
    for(int i=0;i<24;i++){
        for(int j=0;j<9;j++){
            const double a=rings[j],b=rings[j+1];
            const C dye=j==5||j==7?ink(0xf7db9b):tint(color,1.-.055*(i%2)-.017*j);
            paper.face(point(i,b),point(i+1,b),point(i+1,a),point(i,a),dye);
        }
        // Keep the bamboo ribs under the paper even at the outer hem.
        const V bend=point(i,.56)-up*.018,tip=point(i,1.)-up*.014;
        poles.tube(peak-up*.018,bend,.009,.008,Honey,4);
        poles.tube(bend,tip,.009,.012,Honey,4);
        poles.tube(point(i,1.),point(i+1,1.),.013,.013,Lacquer,4);
        if(i%2==0)poles.tube(peak-up*(r*.59),bend,.011,.009,Honey,5);
    }
    poles.tube(peak-up*(r*.63),peak-up*(r*.53),.055,.053,Wood,10);
    poles.tube(peak+up*.012,peak+up*.059,.094,.052,Honey,12);
    poles.ball(peak+up*.052,V(.054),Lacquer,8);
}
void FStreet::Bridge(bool arch){
    double y=arch?Arch:Timber,a=arch?7.75:5.9,b=arch?1.73:1.49;
    int n=arch?40:32;
    Form& f=arch?stone:wood;
    auto p=[&](int i,double side){
        double u=a*(2.*i/n-1);
        return At(u,y+side*b,Deck(u,arch));
    };
    auto under=[&](int i,double side){
        const double u=a*(2.*i/n-1);
        return At(u,y+side*b,arch?-.26+3.53*sqrt(sat(1-sq(u/5.37))):Deck(u,arch)-.34);
    };
    for(int i=0;i<n;i++){
        C c=tint(arch?Ash:Honey,.82+.14*sq(sin(7.33*i)));
        f.face(p(i,-1),p(i+1,-1),p(i+1,1),p(i,1),c);
        f.face(under(i,1),under(i+1,1),under(i+1,-1),under(i,-1),tint(c,.65));
        f.tube(p(i,-1),p(i,1),.012,.012,tint(c,.5),4);
        for(int side:{-1,1}){
            V l=p(i,side),r=p(i+1,side),s=under(i,side),t=under(i+1,side);
            f.face(s,t,r,l,c);
            f.tube(l,r,.085,.085,c);
            if(arch){
                f.tube(s,t,.148,.148,tint(c,1.09),7);
                f.tube(s,l,.019,.019,tint(c,.54),4);
            }
            for(double h:{.33,.82})f.tube(l+Z(h),r+Z(h),.074,.074,c,7);
            if(i%4==0||i==n-1){
                V q=i==n-1?r:l;
                f.tube(q-Z(.11),q+Z(1),.11,.096,c,8);
                f.ball(q+Z(1.064),V(.137,.137,.155),arch?Ash:Honey,8);
                if(!arch)f.tube(q-Z(.05),q-Z(1.69),.09,.124,Wood);
            }else if(arch&&i%2==0)f.tube(l+Z(.31),l+Z(.84),.06,.06,c,6);
        }
    }
}
// A bayside shop: the walkable street runs along the open timber front.
// The plaster gables, roof ribs and eave corners are independent of the railings.
void FStreet::House(V root,int side,double width,double depth,int style){
    const V back(side,0,0),along(0,1,0);
    const double b=width*.5,d=depth*.5,h=style==2?5.45:3.53;
    const bool open=style==0||style==1;
    auto at=[&](double x,double y,double z){return root+back*x+along*y+Z(z);};
    const C plaster=tint(White,.92+.045*cos(root.Y)),frame=style==0?Lacquer:Wood;
    if(open)walls.box(at(depth-.08,0,h*.5),V(.083,b,h*.5),plaster);
    else walls.box(at(d+.07,0,h*.5),V(d-.07,b,h*.5),plaster);
    stone.box(at(d,0,-.025),V(d+.32,b+.17,.19),Ash);
    for(int j:{-1,1}){
        walls.box(at(d,j*(b-.1),h*.5),V(d+.09,.123,h*.5),plaster);
        for(int i=0;i<24;i++){
            double t=(i+.5)/24;
            double rise=.18+1.61*sq(1.-fabs(2*t-1.)*d/(d+1.));
            walls.box(at(t*depth,j*b,h+rise*.5),V(d/24+.005,.114,rise*.5),plaster);
        }
        wood.box(at(d,j*(b+.034),h-.16),V(d+.12,.121,.084),frame);
        for(double u:{.22,.78}){
            V win=at(depth*u,j*(b+.03),h*.54);
            lights.box(win,V(.68,.13,.69),tint(ink(0xffad54),.56));
            for(int k=-3;k<=3;k++){
                wood.box(win+V(k*.214,j*.15,0),V(.026,.047,.73),frame);
                wood.box(win+V(0,j*.17,k*.225),V(.69,.046,.024),frame);
            }
            wood.box(win+V(0,j*.15,-.75),V(.78,.17,.073),frame);
        }
        wood.box(at(0,j*(b-.2),h+ .09),V(.82,.113,.138),frame);
        wood.tube(at(.03,j*(b-.19),h-.65),at(-.61,j*(b-.19),h+.12),.086,.09,frame);
        if(open||style==2)Lamp(wood,lights,at(-.69,j*(b-.22),h-.69),1.05);
    }
    for(double z:{.31,2.86,h-.05}){
        if(open&&z<.5)wood.box(at(0,-1.036,z),V(.135,b-1.036,.107),frame);
        else (open?eaves[style]:wood).box(at(0,0,z),V(.135,b+.23,.107),frame);
    }
    for(int i=0;i<5;i++){
        double y=b*(.5*i-1.);
        wood.box(at(0,y,h*.5),V(.112,.119,h*.5),frame);
        stone.tube(at(0,y,0),at(0,y,.42),.196,.173,Ash,8);
        if(i==4)continue;
        double mid=y+.25*b;
        for(int level=0;level<=(style==2?1:0);level++){
            double z=level?4.17:1.75;
            if(!level&&open)continue;
            if(!level&&i==1){
                wood.box(at(.02,mid,1.41),V(.12,b*.216,1.24),frame);
                for(int k:{-1,1})wood.ball(at(-.119,mid+.13*k,1.5),V(.048,.055,.069),Honey);
                continue;
            }
            lights.box(at(.081,mid,z),V(.058,b*.211,.774),tint(ink(0xffaf58),.42+.16*sq(sin(mid*3+root.Y))));
            for(int j=-3;j<=3;j++)wood.box(at(-.034,mid+j*.064*b,z),V(.059,.032,.824),frame);
            for(double q:{-.77,-.46,.0,.46,.77})wood.box(at(-.059,mid,z+q),V(.071,.227*b,.035),frame);
        }
    }
    if(open){
        Shop(side);
        wood.box(at(.13,-.97,.58),V(.43,b-1.23,.43),Wood);
        wood.box(at(-.05,-.97,1.043),V(.57,b-1.09,.065),Honey);
        for(int k=-3;k<=3;k++){
            double s=.35+.29*sq(sin(k*2.57));
            Ceramic(walls,at(-.16,-.93+k*.77,1.11),s,k%2?Glaze:White);
        }
        for(int i=-1;i<=1;i++){
            V pos=at(5.93,0,1.5+i*.54);
            wood.box(pos,V(.25,b-.17,.043),Honey);
            for(int k=-4;k<=4;k++)Ceramic(walls,pos+V(0,k*.64,.044),.48,k%3?Glaze:Lacquer);
        }
        Swap(leaves,vines[style]);Swap(wood,eaves[style]);
        for(int j=0;j<82;j++){
            double a=j*2.4;
            V q=at(-.73,b*sin(a)*.83,h-.14+.12*cos(7*a));
            V twig=q-Z(.28+.43*sq(sin(j*3.2)));
            wood.tube(q,twig,.015,.009,ink(0x596929),4);
            for(int k=0;k<5;k++){
                V b0=FMath::Lerp(q,twig,k/5.)+R(k*2.4,.072);
                leaves.ball(b0,V(.128,.093,.062),ink(k%2?0x538334:0x889839),6,.08,k);
                if(j%3==0)leaves.ball(twig-Z(k*.076),V(.135-k*.018,.123-k*.014,.085),ink(k%2?0xd9a4ed:0xaf85d6),6);
            }
        }
        Swap(leaves,vines[style]);Swap(tiles,ridges[style]);
    }
    const int count=FMath::CeilToInt((width+1.55)/.205);
    auto roofPoint=[&](double t,double s,int j){
        double e=FMath::Max(0.,fabs(s)-.64)/.36;
        return at(d+j*(d+1.)*t,s*(b+.50+.16*t),h+.19+1.64*sq(1.-t)+e*e*(.18+.49*t*t));
    };
    for(int j:{-1,1}){
        for(int i=0;i<count;i++){
            double s=2.*i/count-1.,u=s+2./count;
            for(int k=0;k<7;k++){
                double v=k/7.,t=(k+1)/7.;
                V a=roofPoint(v,s,j),c=roofPoint(t,s,j);
                tiles.face(a,c,roofPoint(t,u,j),roofPoint(v,u,j),tint(Slate,.84+.16*sq(sin(i*13.+k))));
                tiles.tube(a,c,.038,.044,ink(0x75818b),5);
                if(i==0||i==count-1)tiles.tube(a+Z(.086),c+Z(.086),.108,.109,Slate,7);
                if(k==6){
                    wood.tube(c-Z(.113),roofPoint(t,u,j)-Z(.113),.104,.104,frame,6);
                    tiles.ball(c,V(.067),ink(0x92a2a6),7);
                }
            }
        }
        V tip=roofPoint(1.,j,-1);
        tiles.tube(tip,tip+along*(j*.16)+Z(.36),.109,.019,Slate);
    }
    tiles.tube(at(d,-b-.72,h+2.),at(d,b+.72,h+2.),.167,.167,Slate,10);
    if(open){Swap(tiles,ridges[style]);Swap(wood,eaves[style]);}
    for(int j:{-1,1}){
        if(open&&j>0)continue;
        V p=at(-.71,j*(b-.51),0.);
        Ceramic(walls,p,.77,j>0?Glaze:Honey);
        for(int k=0;k<5;k++)Flower(leaves,p+R(k*2.4,.13)+Z(.4),.35+.07*(k%3),ink(k%2?0xec987f:0xfff1ca));
    }
}

void FStreet::Willow(V p,double size,int seed){
    FRandomStream rng(seed);
    const C bark=ink(0x59432f);
    V fork=p+V(-.39,.12,2.64)*size;
    wood.tube(p-Z(.22),fork,.34*size,.187*size,bark,10);
    for(int b=0;b<9;b++){
        const V branch=fork+R(b*2.4,size*(.91+.071*b))+Z((1.22+1.31*sq(sin(4.2*b)))*size);
        wood.tube(fork,branch,.154*size,.072*size,bark);
        for(int k=0;k<6;k++){
            double a=b*2.4+.21*(k-3);
            V tip=branch+R(a,rng.FRandRange(.41f,1.24f)*size)+Z(rng.FRandRange(-.32f,.57f)*size);
            wood.tube(branch,tip,.052*size,.016*size,bark,5);
            for(int j=0;j<15;j++){
                double t=a+j*.42;V d=R(t,.48*size)+Z(.18*size*cos(2.*t));
                V cut=R(t+1.57,.145*size);
                V mid=FMath::Lerp(branch,tip,.5+.5*sin(5.2*t));
                leaves.face(mid,mid+d-cut,mid+1.58*d-Z(.18*size),mid+d+cut,ink(j%2?0x769c39:0xa2b940));
            }
            for(int j=0;j<3;j++){
                V q=FMath::Lerp(branch,tip,.24+j*.37)+R(a+1.56,.145*(j-1));
                double len=rng.FRandRange(1.2f,3.51f)*size;
                if(fabs(Bank(q))>6.44)len=FMath::Min(len,FMath::Max(.5,q.Z-p.Z-2.26));
                C hue=tint(ink(k%3?0xacc756:0x71aa45),rng.FRandRange(.74f,1.14f));
                for(int i=0;i<10;i++){
                    double u=i*.1;
                    V n=q+R(a+.28*sin(i),.15*size*sq(1.-u))-Z(len*(.043+.111*u));
                    V w=R(a+1.57,.025*size);
                    leaves.face(q-w,q+w,n+w,n-w,hue);
                    for(int s:{-1,1}){
                        V mid=n+R(a+s*.97,.155*size)-Z(.065*size),t=R(a+s*.97+1.57,.057*size);
                        leaves.face(q,mid+t,mid*2.-q-Z(.088*size),mid-t,hue,1.17);
                    }
                    q=n;
                }
            }
        }
    }
}
void FStreet::Build(Plant plant){
    FRandomStream random(33619);
    auto r=[&](double low,double high){return random.FRandRange(low,high);};
    auto ground=[](double u,double y){V p=At(u,y);p.Z=Height(p);return p;};
    // Measure in world space: the quay bends but each roof is straight.
    struct Footprint {V center;double x,y;};
    TArray<Footprint> roofs;
    auto house=[&](V root,int side,double width,double depth,int style){
        House(root,side,width,depth,style);
        roofs.Add(Footprint{root+V(side*depth*.5,0,0),depth*.5+1.13,width*.5+.94});
    };
    auto clearance=[&](V p){
        double distance=100.;
        for(const auto& roof:roofs){
            const V d=p-roof.center;
            distance=FMath::Min(distance,sqrt(sq(FMath::Max(0.,fabs(d.X)-roof.x))+sq(FMath::Max(0.,fabs(d.Y)-roof.y))));
        }
        return distance;
    };
    TArray<V> trunks;
    auto tree=[&](V p,double size,double yaw,bool plum){
        // Maximum horizontal radii of SM_PlumCrown and SM_SongCrown are 5.48 m and 6.65 m.
        size=FMath::Min(size,(clearance(p)-.23)/(plum?5.5:6.7));
        if(size<.49)return;
        for(V q:trunks)if(gap(p,q)<2.8)return;
        trunks.Add(p);
        plant(plum?TEXT("PlumBole"):TEXT("SongBole"),TEXT("Pine"),p,V(size),yaw,0);
        plant(plum?TEXT("PlumCrown"):TEXT("SongCrown"),plum?TEXT("Blossom"):TEXT("Needle"),p,V(size),yaw,0);
    };
    auto nearWillow=[](V p){
        for(V root:Willows)if(gap(root,p)<2.)return true;
        return false;
    };
    Bridge(true);Bridge(false);
    for(int side:{-1,1}){
        for(int j=-36;j<36;j++){
            const V a=At(side*Span,j,Quay),b=At(side*Span,j+1,Quay);
            stone.face(a,b,b-Z(1.6),a-Z(1.6),tint(Ash,r(.67,.81)));
            for(int k=0;k<3;k++){
                V p=a-Z(.32*k),q=b-Z(.32*k);
                stone.tube(p,q,.035,.035,Slate,5);
                stone.tube(p,p-Z(.32),.024,.024,Slate,4);
            }
            V rim(side*.31,0,0);
            stone.face(a-rim*.22,b-rim*.22,b+rim,a+rim,Ash);
            bool dockBay=side==1&&j>=-18&&j<-14;
            if(!dockBay&&fabs(j+.5-Arch)>2.&&fabs(j+.5-Timber)>2.){
                V p=a+rim*.36,q=b+rim*.36;
                if(j%2==0){
                    stone.box(p+Z(.346),V(.112,.119,.41),Ash);
                    stone.ball(p+Z(.802),V(.143),White,7);
                }
                for(double h:{.28,.62})wood.tube(p+Z(h),q+Z(h),.047,.047,Wood,6);
            }
            // Lay flagstones individually. The two halves offset by half a course.
            for(int i=0;i<12;i++){
                double u=Span+.81*i,lo=j+(i%2)*.5;
                auto corner=[&](double l,double v){
                    V p=ground((u+l)*side,lo+v);
                    if(fabs(p.Y-Arch)<1.78&&fabs(Bank(p))<7.75)p.Z=Quay;
                    if(fabs(p.Y-Timber)<1.55&&fabs(Bank(p))<5.9)p.Z=Quay;
                    return p-Z(.013);
                };
                V p=corner(.012,.012),q=corner(.80,.012),s=corner(.80,.99),t=corner(.012,.99);
                stone.face(p,q,s,t,tint(j%9?ink(0xb7b6aa):ink(0xc6bca5),r(.83,1.05)));
                stone.face(p,p-Z(.067),q-Z(.067),q,tint(Ash,.55));
                stone.face(q,q-Z(.067),s-Z(.067),s,tint(Ash,.55));
            }
            for(int i=0;i<44;i++){
                double u=(i+Span)*side;
                auto q=[&](double du,double dy){return ground(u+du*side,j+dy)-Z(.069);};
                reed.face(q(0,0),q(1,0),q(1,1),q(0,1),ink(0x418542));
            }
            if(j%6==0&&!dockBay&&fabs(j-Arch)>3.&&fabs(j-Timber)>3.&&!nearWillow(a)){
                V p=At(side*5.58,j,Quay);
                wood.tube(p,p+Z(2.77),.075,.056,Wood);
                wood.tube(p+Z(2.67),p+V(-side*.48,.02,2.8),.047,.046,Honey);
                Lamp(wood,lights,p+V(-side*.47,.02,2.03),.88);
            }
        }
        for(int i=0;i<6;i++){
            double y=-26.+i*10.4;
            if(i==5&&side==1)continue;
            if(i==4&&side==1){
                V q=ground(15.15,14.3);
                stone.box(q+Z(.55),V(.19,3.62,.57),White);
                tiles.box(q+Z(1.16),V(.35,3.71,.086),Slate);
                roofs.Add(Footprint{q,.35,3.71});
                continue;
            }
            int style=i==2?(side==1?0:1):i%3==0?2:3;
            double x=side*(13.6+fabs(Bend(y+4.5)-Bend(y)));
            house(At(x,y,Quay),side,8.4,6.3,style);
        }
        for(int i=0;i<4;i++){
            double y=-26+17.*i;
            house(ground(side*(28.+i%2*4),y),side,10.9,7.,2);
        }
        // Leave the narrow alleys between houses open. Frame the ends of the street instead.
        for(int end:{-1,1})tree(ground(side*8.9,end*32.4)-Z(.17),.88,side*end*53.,true);
        for(int i=0;i<75;i++){
            double y=r(-35,35),u=r(21,41);
            if(i%4==0){u=r(6,23);y=(i%8?1.:-1.)*r(30,35);}
            if(side>0&&u<27&&y>9&&y<31)continue;
            tree(ground(side*u,y)-Z(.17),r(.57,1.35),i*37.,i%4==0);
        }
        for(int i=0;i<11;i++){
            const double u=44.75+.89*sin(2.2*i);
            tree(ground(side*u,-30.+i*6.)-Z(.17),1.12+.19*cos(i*2.7),71.*i,false);
        }
        for(int i=0;i<230;i++){
            double y=r(-33,33),u=r(5.32,5.78);
            if(fabs(y-Arch)<2.2||fabs(y-Timber)<2.1||(side==1&&(fabs(y+16)<2.93||y>18.)))continue;
            V p=ground(side*u,y)-Z(.071);
            if(i%4==0)Flower(leaves,p,.48,ink(i%3?0xe793cf:0xffedd7));
            plant(i%3?TEXT("Fern0"):TEXT("Bush1"),i%3?TEXT("Fern"):TEXT("Bush"),p-Z(i%3?0:.16),V(r(.32,.78)),i*37.,0);
            if(i%3==0){
                V leaf=At(side*r(3.86,5.06),y,.038);
                leaves.ball(leaf,V(.23,.19,.026),ink(0x629c4d),9,.04,i);
                if(i%5==0)Flower(leaves,leaf,.32,ink(0xffb4bf));
            }
        }
    }
    Willow(Willows[0],.87,11);Willow(Willows[1],.91,37);
    Willow(Willows[2],.87,164);Willow(Willows[3],1.04,45);
    // Under the old tree the path climbs into the bamboo above the alley.
    tree(floorAt(Tree)-Z(.18),.83,163.,false);
    for(int i=0;i<82;i++){
        double u=r(14,24),y=r(12,31);
        if(y>14.6&&y<28.35&&u<22.6)continue;
        V p=ground(u,y)-Z(.18),d=R(i*2.4,.093)+Z(r(.61,.94));
        if(clearance(p)<1.65)continue;
        for(int k=0;k<8;k++){
            wood.tube(p,p+d,.058,.052,ink(0x6a8749),6);
            wood.tube(p,p+Z(.054),.069,.067,ink(0xc2b879),6);
            p+=d;
            if(k>2)for(int j=0;j<5;j++){
                V a=R(j*1.257+i+k),w=R(j*1.257+i+k+1.57,.073);
                leaves.face(p,p+a*.44+w,p+a*.85-Z(.12),p+a*.44-w,ink(j%2?0x90b545:0x659651));
            }
        }
    }
    stone.ball(floorAt(Grove)+Z(.58),V(.63,.41,1.02),ink(0x747568),14,.13);
    for(int i=0;i<190;i++){
        double x=r(13.4,22.6),y=r(20.,28.9);
        V p=ground(x,y);
        if(fabs(y-24.1-.62*sin(x*.69))<1.15){
            if(i%5==0)stone.ball(p-Z(.031),V(.52,.32,.079),Ash,9,.15,i);
            continue;
        }
        plant(TEXT("Fern1"),TEXT("Fern"),p-Z(.06),V(r(.53,1.13)),i*34.,0);
        if(i%4==0)Flower(leaves,p,.42,ink(0xe4abfe));
    }
    V bambooLamp=ground(17.,26.1);
    wood.tube(bambooLamp,bambooLamp+Z(2.65),.062,.064,Wood);
    wood.tube(bambooLamp+Z(2.6),bambooLamp+V(.54,0,2.6),.04,.04,Honey);
    Lamp(wood,lights,bambooLamp+V(.49,0,1.84),1.);
    for(int i=0;i<3;i++)for(int j=0;j<10;j++){
        auto arc=[&](int k){return floorAt(Grove)+V(.076*(k-5),-.41,.68+i*.16+.04*sin(k*.69+i));};
        wood.tube(arc(j),arc(j+1),.022,.022,Honey,5);
    }
    V well=floorAt(Well);
    for(int j=0;j<14;j++){
        double a=j*PI/7;
        stone.box(well+R(a,.71)+Z(.37),V(.136,.162,.36),tint(Ash,r(.69,1.03)),a);
    }
    walls.tube(well,well+Z(.51),.63,.63,ink(0x164354),32);
    for(int j:{-1,1})wood.tube(well+V(.79*j,0,0),well+V(.79*j,0,2.17),.065,.065,Wood);
    wood.tube(well+V(-1.,0,1.84),well+V(1.,0,1.84),.11,.11,Honey);
    wood.tube(well+Z(.81),well+Z(1.79),.027,.027,Honey);
    // Tea seats, kettle and dry towel for Chestnut.
    for(int i=0;i<2;i++){
        V seat=floorAt(Seats[i]),desk=floorAt(Table[i]);
        wood.tube(seat,seat+Z(.412),.121,.089,Wood);
        wood.tube(seat+Z(.38),seat+Z(.466),.27,.27,Honey,14);
        wood.tube(desk,desk+Z(.67),.145,.121,Wood);
        wood.tube(desk+Z(.67),desk+Z(.748),.54,.54,Honey,22);
        Ceramic(walls,desk+Z(.748),.39,Glaze);
        for(double s:{-1.,1.})walls.tube(desk+V(.25*s,.21,.75),desk+V(.25*s,.21,.85),.069,.097,White,12);
        mat.box(seat+V(-.64,0,.023),V(.39,.47,.025),ink(0xd3a560));
    }
    V stove=TeaStove;
    stone.tube(stove,stove+Z(.56),.37,.31,Slate,12);
    lights.tube(stove+Z(.54),stove+Z(.61),.29,.26,Lacquer,12);
    Ceramic(walls,stove+Z(.61),.83,Wood);
    // Dyed cloth hangs on the west bank and reappears as a shop curtain.
    for(int j:{-1,1}){
        V p=ground(-12.42,-5.61+j*3.);
        wood.tube(p,p+Z(3.31),.069,.06,Wood);
    }
    V line=ground(-12.42,-5.61)+Z(3.16);
    wood.tube(line+V(-.82,3.16,0),line+V(.82,-3.16,0),.059,.058,Honey);
    V rail=ground(13.41,-5.3)+Z(3.17);
    wood.tube(rail+V(-.81,2.84,0),rail+V(.81,-2.84,0),.063,.063,Wood);
    for(double s:{-1.,1.}){
        V q=rail+V(-.75*s,2.72*s,0);
        wood.tube(q,q+V(2.54,0,.25),.064,.064,Wood);
    }
    for(int i=-1;i<=1;i++){
        PrintCloth(cloth,line+V(-.494*i,i*1.92,0),1.74,2.37+.16*i,i+1);
        PrintCloth(sign,ground(13.41,-5.3+1.72*i)+Z(3.14),1.64,1.42,i+1);
    }
    for(V p:DyeVats){
        V q=floorAt(p);
        wood.tube(q,q+Z(.73),.47,.56,Honey,18);
        for(double z:{.18,.62})wood.tube(q+Z(z),q+Z(z+.05),.51+.1*z,.51+.1*z,Slate,18);
        walls.tube(q+Z(.73),q+Z(.735),.49,.49,Indigo,18);
    }
    // One straight display bench. Each canopy has its own bay and a bamboo socket.
    const V bench=ParasolBench;
    for(int k=-2;k<=2;k++)wood.box(bench+V(.18*k,0,.72),V(.088,3.32,.048),tint(Honey,1.+k*.04));
    for(int side:{-1,1}){
        wood.box(bench+V(side*.354,0,.58),V(.056,3.23,.088),Wood);
        for(double y:{-3.12,-1.23,1.23,3.12}){
            V leg=bench+V(side*.354,y,0);
            wood.box(leg+Z(.336),V(.071,.071,.336),Wood);
            if(side<0)wood.box(leg+V(.354,0,.19),V(.354,.047,.049),Honey);
        }
    }
    const C papers[]={ink(0xd85838),Indigo,ink(0x60b4a8)};
    for(int i=-1;i<=1;i++){
        const V q=bench+V(.21,2.45*i,.768);
        wood.tube(q,q+Z(.12),.137,.11,Wood,12);
        wood.tube(q+Z(.092),q+Z(.115),.119,.119,Honey,12);
        Umbrella(walls,wood,q+Z(.103),i?.86:1.05,i?-.81:-.58,papers[i+1]);
    }
    // Market day: woven fruit baskets, dye jars and stacks of bamboo steamers.
    for(int i=0;i<5;i++){
        V q=i<3?FruitStand+V(0,(i-1)*.98,0):WestBaskets+V(0,(i-3.5)*.98,0);
        wood.tube(q,q+Z(.47),.32,.419,Honey,14);
        for(int j=0;j<6;j++)wood.tube(q+Z(.075*j),q+Z(.075*j+.025),.33+.016*j,.33+.016*j,Wood,14);
        for(int j=0;j<19;j++){
            double a=j*2.4,d=.068*sqrt(double(j));
            walls.ball(q+R(a,d)+Z(.63-.37*d+.021*sin(a)),V(.087,.086,.086),ink(i%2?0xe89635:0xc0bd51),8);
        }
    }
    for(int i=0;i<4;i++){
        V p=ground(5.32,-17.44+.94*i);
        wood.box(p-Z(.19),V(.53,.46,.18),Honey);
        if(i==0||i==3)wood.tube(p-V(.36,0,1.44),p+V(-.36,0,.42),.096,.09,Wood);
    }
}
}
