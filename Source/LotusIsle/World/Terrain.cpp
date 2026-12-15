#include "World/LandscapeArt.h"
#include "World/WaterGarden.h"

namespace Isles {
using namespace Garden;
void FScene::Tree(V p,double size,bool blossom){
    double yaw=Random(-180,180);
    plant(blossom?TEXT("PlumBole"):TEXT("SongBole"),TEXT("Pine"),p-Z(.137),V(size),yaw,0.);
    plant(blossom?TEXT("PlumCrown"):TEXT("SongCrown"),blossom?TEXT("Blossom"):TEXT("Needle"),p-Z(.137),V(size),yaw,0.);
}
void FScene::Rock(V p,double s,double rise){
    const bool broken=Random()<.56;
    FString mat=broken?TEXT("Crag"):TEXT("Schist");
    s*=broken?.75:1.;
    plant(mat+FString::FromInt(stream.RandRange(0,3)),mat,p-Z(.12*s),V(s,s*Random(.74,1.25),s*rise),Random(-180,180),Random(-15,15));
}
void FScene::Green(V p,FString type,double s){
    bool bush=type==TEXT("Bush");
    if(bush)s*=.78;
    plant(type+FString::FromInt(type==TEXT("Floret")?0:stream.RandRange(0,2)),type,p-Z(bush?.16*s:.034),V(s,s,s*Random(.81,1.24)),Random(-180,180),Random(-8,8));
}
void FScene::Floor(){
    const bool sea=region==ERegion::Sea;
    const double step=.422;
    const int n=sea?69:68,m=sea?38:78;
    // Smooth shared vertices across a continuous surface. Natural cuts in the
    // actual geometry expose the original lake and its real-time reflection.
    auto sample=[&](V q){return Terrain(region,q);};
    for(int i=-m;i<=m;i++)for(int j=-n;j<=n;j++){
        V q=V(j,i,0)*step;double h=sample(q);
        V a(1,0,0),b(0,1,0);
        V normal=V(sample(q-a*.116)-sample(q+a*.116),sample(q-b*.116)-sample(q+b*.116),.232).GetSafeNormal();
        const double path=PathDistance(region,q);
        const double dirt=sat(1.55-path+.29*cos(q.X*2.51+q.Y*1.48));
        C brush=FMath::Lerp(ink(0x347237),ink(0xcc9f64),float(dirt));
        if(sea)brush=ink(0xd8c08b);
        int v=soil.vert(Origin(region)+q+Z(h),normal,brush);
        if(i>-m&&j>-n){
            int a0=v-2*n-2,b0=v-1;
            soil.tri(a0,a0+1,v);soil.tri(a0,v,b0);
        }
    }
    if(region==ERegion::Temple||region==ERegion::Frost){
        bool mountain=region==ERegion::Frost;
        V p=PoolCenter(region);
        pool.vert(p,Z(1),C::White);
        // A submerged mineral bed stays snow-free and receives the same
        // animated caustics as the island shallows.
        shallow.vert(p-Z(.49),Z(1),C::White);
        for(int i=0;i<56;i++){
            V d=R(i*PI/28)*V(mountain?3.66:3.82,mountain?3.05:3.56,1.);
            pool.vert(p+d,Z(1),C::White);
            pool.tri(0,i+1,(i+1)%56+1);
            shallow.vert(p+d*.81-Z(.49),Z(1),C::White);
            shallow.tri(0,i+1,(i+1)%56+1);
            if(i%2==0&&i!=28)Rock(p+d*1.045-Z(.16),Random(.31,.97),Random(.79,1.34));
        }
    }
    if(region==ERegion::Bamboo||region==ERegion::Sea||region==ERegion::Stars){
        for(int i=0;i<72;i++){
            V q(0);double a=i*2.4;
            if(region==ERegion::Bamboo)q=V(Stream(i*.63-22.)+(i%2?2.16:-2.16),i*.63-22.,0);
            else if(region==ERegion::Stars)q=V(cos(a)*16.06,sin(a)*13.72,0);
            else q=V((i%3-1)*16.,(1-i%3)*3.36,0)+V(cos(a)*7.65,sin(a)*6.9,0);
            if(PathDistance(region,q)<1.24||Terrain(region,q)<-.64)continue;
            Rock(Origin(region)+q+Z(.01),Random(.45,1.35),Random(.76,1.77));
        }
    }
}
void FScene::Banks(){
    const bool hot=region==ERegion::Frost,temple=region==ERegion::Temple;
    const bool flowers=region==ERegion::Flowers;
    if(!hot&&!temple&&!flowers&&region!=ERegion::Stars)return;
    const V center=PoolCenter(region);
    const V size=hot?V(3.66,3.05,1.):temple?V(3.82,3.56,1.):flowers?V(6.75,4.85,1.):V(15.8,13.35,1.);
    auto edge=[&](double a,double radius){return center+R(a,radius)*size;};
    if(hot||temple){
        // The southern slope is below the waterline. Close it with a
        // continuous wet stone shelf, covered in places by natural outcrops.
        auto lip=[&](double a){
            return edge(a,.952+.018*sin(a*9.)+.025*cos(a*5.))+Z(.081+.043*sin(a*11.));
        };
        for(int j=0;j<96;j++){
            const double a=j*PI/48.,b=(j+1)*PI/48.;
            const V s=lip(a),e=lip(b),l=edge(a,1.074),n=edge(b,1.074);
            const C c=ink(hot?0x849999:0x767765);
            bed.face(edge(a,.70)-Z(.57),s,e,edge(b,.70)-Z(.57),tint(c,.72));
            bed.face(s,l,n,e,c);
            bed.face(l,l-Z(.94),n-Z(.94),n,tint(c,.78));
            if(Random()<.26)continue;
            const double radius=Random(.13,.36);
            bed.ball(s+R(a,Random(-.08,.19))-Z(.069),V(radius*.82,radius*1.32,radius*.64),
                     tint(c,Random(.61,1.12)),8,.23,a);
        }
    }
    // Clusters of different sizes break up the continuous ellipse of the
    // shoreline. All pebbles sit in the terrain, below the reflection plane.
    for(int i=0;i<(region==ERegion::Stars?68:41);i++){
        const double a=i*2.39996;
        V base=edge(a,Random(.55,.98));
        for(int j=0;j<9;j++){
            const V q=base+R(j*2.39996,Random(.04,.83));
            const double height=Terrain(region,q-Origin(region));
            if(height>center.Z-.046)continue;
            const double radius=Random(.063,.27);
            const C tone=ink(j%3==0?0x536e6c:j%3==1?0x84795c:0x92a197);
            bed.ball(V(q.X,q.Y,height-.021),V(radius,radius*.72,radius*Random(.5,.85)),tone,7,.18,a+j);
        }
    }
    if(hot)return;
    for(int i=0;i<75;i++){
        const double a=i*2.39996;
        if(cos(4.2*a+.36)<.21)continue;
        const V base=edge(a,temple?.878:.94);
        if(region==ERegion::Stars&&fabs(base.X)<2.63)continue;
        const double depth=center.Z-Terrain(region,base-Origin(region));
        if(depth<.052||depth>.73)continue;
        for(int j=0;j<11;j++){
            const double h=Random(.12,.54);
            const V root=base+R(j*2.4,.16)-Z(depth+.05);
            const V d=R(a+j*2.4),side=R(a+j*2.4+PI*.5,.028);
            const V bend=root+Z(depth+h*.56)+d*.08;
            const C tone=ink(j%2?0x47713d:0x7f9d48);
            leaves.face(root-side,root+side,bend+side,bend-side,tone);
            leaves.face(bend-side,bend+side,bend+d*.13+Z(h*.39)+side*.05,bend+d*.13+Z(h*.39),tint(tone,1.19));
        }
    }
}
void FScene::Border(){
    const bool sea=region==ERegion::Sea;
    const bool frost=region==ERegion::Frost;
    // Distinct silhouettes at the rim, composed like a layered scholar's rock.
    for(int i=0;i<134;i++){
        double a=i*2.39996,r=Random(.965,1.12);
        if(sea){
            if(i>41)break;
            int isle=i%3;
            V q((isle-1)*16.+cos(a)*Random(8.2,10.33),(1-isle)*3.5+sin(a)*Random(7.4,8.6),-.27);
            if(fabs(q.Y)<4.3&&fabs(q.X)<22.)continue;
            Rock(Origin(region)+q,Random(.53,1.47),Random(.93,2.3));continue;
        }
        double x=cos(a)*r*(region==ERegion::Stars?24.:22.45);
        double y=sin(a)*r*(region==ERegion::Bamboo?29.:22.82);
        if(region==ERegion::Bamboo&&fabs(x-Stream(y))<2.26)continue;
        V p=Ground(x,y);
        double h=Random(1.45,3.25)*(y>0?1.14:.58);
        if(frost)h*=1.61;
        Rock(p-Z(.71),Random(1.24,3.56),h);
        if(i%3==0&&y>0)Rock(p+V(1.,2.,-.36),Random(1.14,3.41),h*1.53);
        if(i%4==0&&p.Z>.2&&y>-10.){
            if(frost)Fir(p,Random(.65,1.26));
            else if(region==ERegion::Temple)Maple(p,Random(.67,1.16));
            else Tree(p,Random(.47,1.08),region==ERegion::Flowers);
        }
    }
    if(!sea){
        for(int j=-9;j<=9;j++){
            V p=At(region,j*4.31,Random(27.,39.)+(region==ERegion::Bamboo?7.:0.),-.87);
            double s=Random(3.6,8.4);
            Rock(p,s,(frost?4.6:2.39)*Random(.68,1.35));
            if(j%3==1)Rock(p+V(1.3,2,0),s*.82,frost?6.:3.3);
        }
    }else{
        for(int j=0;j<7;j++){
            V p=At(region,j*9.77-30.,Random(20,32),-.67);
            Rock(p,Random(3.4,7.8),Random(.69,1.83));
            Rock(p+V(2.4,-1.,.36),2.1,Random(1.9,3.7));
        }
    }
}
void FScene::Woods(){
    const bool sea=region==ERegion::Sea,frost=region==ERegion::Frost;
    int n=sea?2850:frost?2350:10300;
    for(int j=0;j<n;j++){
        V q(Random(-24,24),Random(-26,26),0);
        if(Rim(region,q)>.98)continue;
        V p=Origin(region)+q;
        if(!Walkable(p)||Terrain(region,q)<.32)continue;
        double deck=0.;if(Deck(region,q,deck))continue;
        double d=PathDistance(region,q);
        if(d<.92+Random(0,.5))continue;
        bool open=true;
        for(int i=0;i<SiteCount(region);i++)if(gap(p,Site(region,i))<1.55)open=false;
        for(auto& e:Trails())if(region==e.from&&gap(p,e.place)<1.69)open=false;
        if(!open)continue;
        p=floorAt(p)-Z(.113);
        double a=Random(),s=Random(.69,1.42);
        if(region==ERegion::Bamboo&&q.X>2.1&&q.X<10&&q.Y>-6.1&&q.Y<13.4)continue;
        if(region==ERegion::Temple&&fabs(q.X)<5.75&&q.Y>4.8)continue;
        if(d>3.42&&a<(region==ERegion::Temple?.0026:.009)&&Rim(region,q)>.78){
            if(sea)Palm(p,s*.83);
            else if(frost)Fir(p,s*.82);
            else if(region==ERegion::Temple)Maple(p,s*.8);
            else Tree(p,s*.69,region==ERegion::Flowers);
        }else if(a<.088){
            if(a<.034&&d>2.92)Rock(p,s*.52,1.33);
            else Rock(p,s*.21,.71);
        }else if(frost){
            if(a<.31)Green(p,TEXT("Bush"),s*.68);
        }else if(sea){
            if(a<.41&&Rim(region,q)<.6)Green(p,TEXT("Fern"),s);
        }else{
            auto species=a<.18?TEXT("Bush"):a<.38?TEXT("Fern"):a<.49?TEXT("Floret"):TEXT("Grass");
            Green(p,species,a>.38?s*1.45:s);
        }
    }
}
void FScene::Gates(){
    for(const FPortal& portal:Trails())if(portal.from==region){
        V q=portal.place-Origin(region);
        V base=P(q.X+1.24,q.Y);
        V top=base+Z(2.07);
        timber.tube(base-Z(.57),top+Z(.38),.105,.085,ink(0x70361d),9);
        stone.tube(base-Z(.25),base+Z(.19),.22,.18,ink(0xb1a58b),9);
        timber.box(top,V(.81,.105,.237),ink(0xaa5e24));
        timber.box(top+Z(.28),V(.92,.19,.049),ink(0x673521));
        double sign=q.X<0?-1:1;
        for(int j:{-1,1}){
            lamps.tube(top+V(.19*sign,-.111,0),top+V(-.135*sign,-.111,j*.128),.022,.01,ink(0xffcd70),5);
        }
        Lamp(top-V(.51,0,.73),.84);
        lightPoints.Add(top-Z(.66));
        for(int i=-2;i<=2;i++)stone.box(floorAt(portal.place+V(0,.46*i,0))-Z(.061),V(1.13,.218,.058),ink(0xcbbc9d));
    }
}
void FScene::Build(){
    Floor();Border();Woods();Gates();
    switch(region){
        case ERegion::Bamboo:Valley();break;
        case ERegion::Flowers:Wetlands();break;
        case ERegion::Stars:Lake();break;
        case ERegion::Frost:Summit();break;
        case ERegion::Temple:Abbey();break;
        case ERegion::Sea:Islands();break;
        default:break;
    }
    Banks();
}
}
