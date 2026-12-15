#include "Scene/Courtyard.h"

namespace Garden {
void GardenSection(const Form& data,Mesh* mesh,int section,double metres){
    if(data.points.IsEmpty()){mesh->ClearMeshSection(section);return;}
    TArray<FVector2D> uv;TArray<FProcMeshTangent> tangents;
    uv.Reserve(data.points.Num());tangents.Reserve(data.points.Num());
    for(int i=0;i<data.points.Num();i++){
        const V normal=data.normals[i];
        const V axis=fabs(normal.Z)>.61?V(0,1,0):(fabs(normal.X)>.71?V(0,1,0):V(1,0,0));
        const V tangent=(axis-normal*(normal|axis)).GetSafeNormal();
        const V vertical=fabs(normal.Z)>.61?V(-1,0,0):V(0,0,-1);
        const V p=data.points[i]/(100*metres);
        uv.Add(FVector2D(p|axis,p|vertical));
        tangents.Add(FProcMeshTangent(tangent,(vertical|(normal^tangent))<0));
    }
    mesh->CreateMeshSection(section,data.points,data.indices,data.normals,uv,data.colors,tangents,false);
}
namespace {
void Lash(Form& f,V at,double radius){
    const C cord=ink(0xd4bc87);
    for(int i=0;i<3;i++){
        const double h=(i-1)*.018;
        for(int j=0;j<8;j++){
            const double a=j*PI*.25,b=(j+1)*PI*.25;
            f.tube(at+R(a,radius)+Z(h),at+R(b,radius)+Z(h),.009,.009,cord,4);
        }
    }
    f.tube(at+V(-radius,-.035,-.044),at+V(radius,-.035,.044),.013,.013,cord,4);
}
void Leaf(Form& f,V at,V direction,double width,C color){
    const V side=V(-direction.Y,direction.X,0).GetSafeNormal()*width;
    const V middle=at+direction*.53+Z(width*.18);
    f.face(at,middle-side,at+direction,middle, color,1.13);
    f.face(at,middle,at+direction,middle+side,tint(color,.86),1.08);
}
void FlowerSpray(Form& f,V at,int index){
    const double length=.35+.19*(.5+.5*cos(index*2.71));
    f.tube(at,at+Z(-length),.011,.003,ink(0x6a7d40),5);
    for(int i=0;i<7;i++){
        const double t=i/7.,a=i*2.4+index;
        const V centre=at+R(a,.055*(1.-t))+Z(-length*t);
        const V out=R(a,.075*(1.-.65*t)),wide=R(a+PI*.5,.045*(1.-.5*t));
        const C color=ink(i<3?0x9274bb:i<5?0xb49ad1:0xd7bce9);
        f.face(centre,centre+out*.65-wide-Z(.012),centre+out+Z(-.063),centre+out*.65+wide-Z(.012),color,1.1);
        f.face(centre+Z(.012),centre-out*.42-wide*.45,centre-out*.65-Z(.031),centre-out*.42+wide*.45,tint(color,.84));
    }
}
}
void BuildRepairs(Form& timber,Form& greenery,Form& stone,Form& paper,int rank){
    const C bamboo=ink(0xba955a),wood=ink(0x714d36),dark=ink(0x49372d);
    // A low sill and a watering can make the working garden readable before repairs.
    stone.box(V(20.38,-2.92,.66),V(.30,.39,.055),ink(0xaaa68e));
    timber.tube(V(20.39,-2.92,.74),V(20.39,-2.92,1.03),.16,.14,ink(0x628b82),12);
    timber.tube(V(20.25,-2.95,.88),V(20.04,-3.03,1.04),.045,.025,ink(0x6d9b8c),8);
    for(int i=0;i<12;i++){
        double a=i*PI/12.,b=(i+1)*PI/12.;
        timber.tube(V(20.39,-2.92,1.035)+V(.19*cos(a),0,.17*sin(a)),
                    V(20.39,-2.92,1.035)+V(.19*cos(b),0,.17*sin(b)),.018,.018,ink(0x4d736c),5);
    }
    if(rank<1)return;
    for(int i=0;i<17;i++){
        const V base(20.53+.418*i,-4.12,.61);
        const double height=i%4==0?1.02:.77+.065*sin(i*1.7);
        timber.tube(base-Z(.055),base+Z(height),.047,.040,tint(bamboo,.9+.08*cos(i)),8);
        for(double h:{.23,.48,.70})if(h<height)timber.tube(base+Z(h),base+Z(h+.026),.053,.053,ink(0x8e713e),8);
        timber.box(base+Z(height+.009),V(.035,.035,.012),ink(0xd9bc79),.2);
        for(double h:{.29,.64})Lash(timber,base+Z(h),.053);
    }
    for(double h:{.90,1.25})timber.tube(V(20.48,-4.065,h),V(27.31,-4.065,h),.034,.034,wood,8);
    for(int i=0;i<16;i++){
        const V a(20.53+.418*i,-4.10,.91);
        timber.tube(a,a+V(.418,0,.34),.017,.017,bamboo,5);
        timber.tube(a+Z(.34),a+V(.418,0,0),.017,.017,tint(bamboo,.83),5);
    }
    if(rank<2)return;
    for(int sign:{-1,1}){
        const V base(23.9+sign*3.17,-1.44,.62);
        stone.box(base-Z(.015),V(.20,.20,.085),ink(0x9c9e8b));
        timber.box(base+Z(1.31),V(.085,.085,1.31),wood);
        timber.box(base+Z(2.52),V(.13,.13,.10),dark);
        timber.tube(base+V(-sign*.02,0,1.91),base+V(-sign*.63,0,2.58),.049,.049,wood,8);
        timber.box(base+Z(2.68),V(.22,.17,.075),bamboo);
        for(double h:{.12,2.28})Lash(timber,base+Z(h),.10);
    }
    for(int j=0;j<3;j++){
        const double y=-1.10-j*.32;
        timber.box(V(23.9,y,3.28),V(3.49,.055,.068),wood);
        for(int i=0;i<15;i++){
            const double x=20.58+i*.473;
            if(j==0)timber.box(V(x,-1.42,3.39),V(.029,.61,.036),tint(bamboo,.88+.08*cos(i)));
        }
    }
    for(int vine=0;vine<3;vine++){
        V previous=V::ZeroVector;
        for(int i=0;i<=46;i++){
            const double t=i/46.;
            const V p(20.70+6.45*t,-1.43+.29*sin(t*10.4+vine*2.1),3.47+.07*sin(t*12.7+vine));
            if(i)timber.tube(previous,p,.022,.018,ink(0x66593a),6);
            for(int side:{-1,1}){
                const V dir=R(vine+i*.62+side*1.2,.23+.08*cos(i));
                Leaf(greenery,p,dir+Z(.04),.075,ink(side<0?0x6a8c48:0x88a55a));
            }
            if((i+vine)%3==0)FlowerSpray(greenery,p-Z(.055),i+vine*17);
            previous=p;
        }
    }
    if(rank<3)return;
    for(int sign:{-1,1}){
        const V top(23.9+sign*3.17,-1.73,3.27),centre=top-Z(.58);
        timber.tube(top,centre+Z(.23),.014,.014,ink(0xa98c5d),5);
        for(double z:{-.23,.23})timber.box(centre+Z(z),V(.22,.22,.024),dark);
        timber.tube(centre-Z(.202),centre-Z(.012),.037,.034,ink(0xe6c68b),8);
        timber.tube(centre-Z(.012),centre+Z(.018),.004,.003,ink(0x4c392c),4);
        for(int i:{-1,1})for(int j:{-1,1})
            timber.box(centre+V(i*.188,j*.188,0),V(.018,.018,.23),wood);
        for(int i:{-1,1}){
            paper.face(centre+V(-.17,i*.185,-.20),centre+V(.17,i*.185,-.20),centre+V(.17,i*.185,.20),centre+V(-.17,i*.185,.20),ink(0xe1ad72));
            paper.face(centre+V(i*.185,-.17,-.20),centre+V(i*.185,.17,-.20),centre+V(i*.185,.17,.20),centre+V(i*.185,-.17,.20),ink(0xd5a36a));
        }
        timber.tube(centre-Z(.27),centre-Z(.42),.012,.018,ink(0xb88750),6);
    }
}
V FloatingLanternPosition(int index,double seconds){
    // Loose eddies in open water. The whole flotilla follows the same slow
    // current, so only the small local orbit changes the separation of a pair.
    static const V centres[]={
        {-6.8,-15.3,0},{-5.1,-17.2,0},{-3.9,-14.6,0},{-1.7,-15.4,0},
        {-6.3,-20.8,0},{-3.4,-21.7,0},{-1.1,-19.6,0},
        {1.3,-16.9,0},{3.7,-15.1,0},{5.2,-17.2,0},{3.4,-18.8,0},
        {1.4,-22.5,0},{4.8,-23.4,0},{7.3,-21.8,0},
        {7.5,-15.3,0},{9.2,-13.6,0},{11.5,-14.1,0},{10.1,-16.2,0},
        {9.4,-19.6,0},{12.2,-20.2,0},{13.7,-17.9,0},
        {13.3,-11.8,0},{15.5,-10.1,0},{17.8,-11.5,0},{16.3,-13.6,0},
        {19.8,-15.2,0},{17.2,-16.4,0},{18.4,-18.8,0},
        {15.6,-21.1,0},{12.1,-23.7,0}
    };
    static_assert(UE_ARRAY_COUNT(centres)==LotusCount);
    const double phase=index*2.39996+seconds*(.094+.016*cos(index*1.3));
    const V current(.51*sin(seconds*.061),.34*cos(seconds*.083),0);
    return centres[index]+current+R(phase,.29)+Z(.032+.009*sin(seconds*1.68+phase));
}
void FloatingLantern(Form& petals,Form& flame,Form& glints,V at,V towardEye,int index,double seconds,double brightness){
    const double phase=index*2.39996,yaw=phase+.34*sin(seconds*.13+phase);
    const double size=1.+.17*cos(phase*1.7);
    const double light=brightness*(.97+.03*sin(seconds*3.7+phase));
    const C rose=ink(index%3==0?0xff9857:index%3==1?0xf45f50:0xff7956);
    const C gold=ink(0xffc36a);
    // Two offset whorls. Lift the folds above each edge and let the light
    // fall off from the centre to the coral-coloured outer paper tips.
    for(int layer=0;layer<2;layer++){
        for(int i=0;i<8;i++){
            const double a=yaw+(i+.5*layer)*PI*.25;
            const V out=R(a,size),wide=R(a+PI*.5,size);
            const V base=at+out*.08+Z(size*(.014+.038*layer));
            const V mid=at+out*(layer?.184:.276)+Z(size*(layer?.128:.059));
            const V tip=at+out*(layer?.249:.392)+Z(size*((layer?.259:.152)+.019*sin(i*2.4+phase)));
            const V crease=mid+Z(.036*size),edge=wide*(layer?.083:.119);
            const V n=((mid-base)^wide).GetSafeNormal();
            const int k=petals.vert(base,n,tint(gold,light));
            petals.vert(mid-edge,n,tint(layer?gold:rose,light*.73));
            petals.vert(crease,n,tint(layer?gold:rose,light));
            petals.vert(mid+edge,n,tint(layer?gold:rose,light*.83));
            petals.vert(tip,n,tint(rose,light*(layer?.98:.68)));
            petals.tri(k,k+1,k+2);petals.tri(k,k+2,k+3);
            petals.tri(k+1,k+4,k+2);petals.tri(k+2,k+4,k+3);
        }
    }
    flame.tube(at-Z(.024),at+Z(.082*size),.145*size,.163*size,tint(rose,.45*light),12);
    flame.tube(at+Z(.081*size),at+Z(.218*size),.122*size,.108*size,tint(ink(0xffdd89),light),10);
    const V wick=at+Z(.218*size);
    flame.tube(wick,wick+Z(.126*size)+R(yaw,.024*size),.058*size,.005,tint(ink(0xfff5ca),light),8);

    // The lake already reflects the opaque flower. Add only the broken
    // highlights on the near side, in the translucent slot above the lake.
    const V side(-towardEye.Y,towardEye.X,0);
    const V water(at.X,at.Y,.009);
    for(int i=0;i<8;i++){
        const double f=i/8.,wave=phase+i*5.87+seconds*2.2;
        const double width=size*(.27-.13*f)*(.78+.21*cos(wave*1.38));
        const V p=water+towardEye*(size*(.19+.104*i+.026*sin(wave)))+side*(.12*sin(wave*.81));
        const V across=side*width,depth=towardEye*(size*(.048-.028*f));
        const C warm=tint(gold,light*(1.-.62*f)*(.86+.13*sin(wave)));
        const C edge=tint(warm,.43);
        const int k=glints.vert(p-across,Z(1),edge);
        glints.vert(p-depth,Z(1),warm);glints.vert(p+across,Z(1),edge);glints.vert(p+depth,Z(1),warm);
        glints.tri(k,k+1,k+2);glints.tri(k,k+2,k+3);
    }
}
}
