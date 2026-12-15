#include "Garden.h"
#include "Birds.h"

namespace Garden {
namespace {
double ease(double x){x=sat(x);return x*x*(3.-2.*x);}
struct Profile {double x,h,breadth,depth;};

// Continuous curved cross sections. The transported frame keeps the folded throat
// and the taper from breast to tail smooth as the spine changes direction.
struct FHeron {
    Form& mesh;
    V p,u,v,z;
    double stroke,activity;
    const C snow=ink(0xfffdf4), pearl=ink(0xedeff1), midnight=ink(0x253749);
    V pt(double a,double b,double c)const{return p+u*a+v*b+z*c;}
    void loft(std::initializer_list<Profile> profile,C hue,int sides=14){
        const Profile* path=profile.begin();
        const int count=int(profile.size());
        auto axis=[&](int i){return pt(path[i].x,0,path[i].h);};
        for(int i=0;i<count;i++){
            V normal=(axis(FMath::Min(i+1,count-1))-axis(FMath::Max(0,i-1))).GetSafeNormal();
            V up=(normal^v).GetSafeNormal()*v.Size();
            int base=mesh.points.Num();
            for(int j=0;j<sides;j++){
                double a=2.*PI*j/sides;
                V radial=v*(cos(a)*path[i].breadth)+up*(sin(a)*path[i].depth);
                V n=v*(cos(a)*path[i].depth)+up*(sin(a)*path[i].breadth);
                mesh.vert(axis(i)+radial,n,tint(hue,.915+.082*sin(a)));
                if(i){
                    int k=base+j,l=base+(j+1)%sides;
                    mesh.tri(k-sides,l-sides,l);mesh.tri(k-sides,l,k);
                }
            }
        }
    }
    // A feather has a raised central shaft, asymmetric vanes and a swept tip.
    void plume(V root,V tip,V halfWidth,V bend,V surface,C c,double side,int steps=6){
        int base=mesh.points.Num();
        V forward=tip-root;
        V n=surface.GetSafeNormal();
        V across=halfWidth.GetSafeNormal();
        for(int i=0;i<=steps;i++){
            double f=double(i)/steps;
            double width=(.57+.43*ease(f*3.7))*(1.-.985*ease((f-.62)/.38));
            V mid=root+forward*f+bend*(4.*f*(1.-f));
            double glow=.90+.097*f;
            V raised=n*(.12*halfWidth.Size()*width);
            mesh.vert(mid-halfWidth*(width*.83),n-across*.16,tint(c,glow*.903));
            mesh.vert(mid+raised,n,tint(c,glow*1.035));
            mesh.vert(mid+halfWidth*width,n+across*.14,tint(c,glow*.97));
            if(i)for(int k=0;k<2;k++){
                int l=base+3*i+k;
                if(side>0){mesh.tri(l-3,l,l+1);mesh.tri(l-3,l+1,l-2);}
                else{mesh.tri(l-3,l+1,l);mesh.tri(l-3,l-2,l+1);}
            }
        }
    }
    void wing(double side){
        constexpr int rows=16;
        V spine[rows+1],rays[rows+1],ups[rows+1],aft[rows+1];
        V current=pt(.145,side*.099,.063);
        const double recovery=(.5+.5*cos(stroke-.31))*activity;
        const double reach=1.-.108*recovery;
        int first=mesh.points.Num();
        for(int i=0;i<=rows;i++){
            double f=double(i)/rows;
            double phase=stroke-.33*f-.79*f*f;
            double lift=.104+.062*f+activity*(.716*sin(phase)+.14*sin(2.*phase+.2)+.12*f);
            double sweep=.21*sin(PI*f*1.67)-(.32+.86*recovery)*ease((f-.42)*1.8);
            V ray=v*(side*cos(lift))+z*sin(lift);
            V normal=z*cos(lift)-v*(side*sin(lift));
            V along=(ray+u*sweep).GetSafeNormal()*u.Size();
            if(i)current+=along*(1.055*reach/rows);
            spine[i]=current;rays[i]=ray;ups[i]=normal;
            double chord=.37+.101*sin(PI*f)-.29*pow(f,3.);
            V back=-u*chord+normal*(.04*sin(phase-1.)*activity-.038*f);
            aft[i]=back;
            // Cambered flight surface under the visible overlapping feather rows.
            for(int j=0;j<=5;j++){
                double q=j/5.;
                V at=current+back*(q*.95-.045)+normal*(.062*sin(q*PI)*(1.-.69*f));
                mesh.vert(at,normal+u*(.39*cos(q*PI)),tint(pearl,1.-.11*q));
                if(i&&j){
                    int l=first+i*6+j;
                    if(side>0){mesh.tri(l-7,l-1,l);mesh.tri(l-7,l,l-6);}
                    else{mesh.tri(l-7,l,l-1);mesh.tri(l-7,l-6,l);}
                }
            }
        }
        auto sample=[](const V* values,double f){
            double q=sat(f)*rows;int i=FMath::Min(int(q),rows-1);
            return FMath::Lerp(values[i],values[i+1],q-i);
        };
        // Broad inner secondaries blend into ten splayed outer primaries.
        for(int i=0;i<23;i++){
            double f=(i+.5)/23.;
            double hand=ease((f-.51)/.51);
            V normal=sample(ups,f),out=sample(rays,f),back=sample(aft,f),s=sample(spine,f);
            V origin=s+back*.32+normal*.023;
            double length=.35+.117*sin(f*PI)+.129*hand;
            double fan=.09+hand*1.16;
            V end=origin+(-u*cos(fan)+out*sin(fan))*length;
            end+=normal*(.071*sin(stroke-1.17-f)*activity-.065*hand-.026);
            V width=(out*cos(fan)+u*sin(fan))*(.043+.032*hand);
            plume(origin,end,width,normal*.044,normal,tint(snow,.945+.043*cos(i*2.4)), -side);
            // Coverts follow the leading edge rather than moving as a flat fan.
            V a=s+back*.073+normal*.018;
            V b=s+back*.83+normal*.042+out*(.024+.094*hand);
            plume(a,b,out*.041,normal*(.054-.026*f),normal,pearl,-side,4);
        }
    }
    void draw(){
        const double size=u.Size();
        loft({{-.554,.034,.001,.004},{-.454,.029,.043,.046},{-.32,.025,.083,.086},
              {-.22,.018,.117,.115},{-.06,.006,.145,.136},{.078,0,.157,.15},
              {.20,.003,.146,.147},{.29,.021,.114,.12},{.343,.04,.084,.088},
              {.374,.065,.008,.008}},pearl,20);
        // Retracted S-neck; a soft throat tuft masks the return bend.
        loft({{.177,-.012,.124,.115},{.266,-.006,.12,.118},{.342,.016,.095,.094},
              {.387,.061,.08,.078},{.392,.118,.067,.061},{.36,.17,.061,.056},
              {.32,.209,.057,.051},{.314,.246,.055,.051},{.344,.279,.057,.054},
              {.414,.284,.059,.056},{.481,.276,.068,.061}},snow,16);
        loft({{.392,.276,.036,.044},{.445,.294,.072,.076},{.51,.299,.086,.086},
              {.567,.288,.072,.071},{.618,.274,.047,.044},{.643,.271,.022,.023}},snow,18);
        loft({{.568,.276,.054,.03},{.635,.272,.046,.029},{.74,.265,.029,.022},
              {.91,.258,.013,.009},{1.017,.251,.001,.001}},midnight,10);
        for(int j=0;j<7;j++){
            double s=(j-3)/3.;
            plume(pt(-.254,.056*s,.047),pt(-.628+.06*s*s,.143*s,.022+.027*s*s),
                  v*.043,z*.022,z,pearl,-1.,4);
        }
        for(double side:{-1.,1.}){
            auto ball=[&](V c,double r,C color){mesh.ball(c,V(size*r),color,9);};
            V eye=pt(.538,side*.078,.302);
            ball(eye,.022,ink(0xd19a32));
            ball(eye+v*(side*.01),.0145,ink(0x0e1722));
            ball(eye+v*(side*.022)+u*.004+z*.004,.0043,snow);
            mesh.tube(pt(.56,.071*side,.293),pt(.648,.042*side,.278),.014*size,.009*size,ink(0xdcb55a),7);
            mesh.tube(pt(.623,.044*side,.265),pt(.942,.009*side,.254),.004*size,.001*size,ink(0x101c23),5);
            // Fine, swept-back occipital plumes.
            for(int i=0;i<2;i++){
                double dy=side*(.028+i*.014);
                plume(pt(.471,dy,.351),pt(.17-i*.061,dy*1.8,.289+.019*i+.027*sin(stroke-.8+i)),
                      z*.008,z*.04,v*side,snow,side,7);
            }
            for(int i=0;i<6;i++){
                double k=i/6.;
                plume(pt(.34,.067*side,.077-.093*k),pt(.097,.146*side,-.044-.083*k),z*.023,
                      v*(.028*side),v*side,snow,side,4);
                plume(pt(.08,.107*side,.115-.045*k),pt(-.53,.092*side,.056+.036*k),
                      v*.022,z*(.065-.043*k),z,pearl,-1.,5);
            }
            V hip=pt(-.126,.054*side,-.043),hock=pt(-.55,.061*side,-.104);
            V heel=pt(-.985,.075*side,-.14+.025*sin(stroke+.17*side));
            mesh.tube(hip,hock,.023*size,.014*size,midnight,8);
            ball(hock,.018,midnight);
            mesh.tube(hock,heel,.015*size,.01*size,midnight,7);
            for(int i=-1;i<=1;i++)
                mesh.tube(heel,heel-u*(.14-.031*abs(i))+v*(side*.039*i)-z*.034,
                    .009*size,.002*size,ink(0xe8af35),6);
            wing(side);
        }
    }
};
}

void Fly(Form& mesh,V location,double heading,double time,double seed,double size,double bankAngle){
    // Brief glides between downstrokes; each bird has its own cycle.
    const double phase=6.73*time+.21*sin(time*2.2+seed)+seed*2.7-1.145;
    const double power=.09+.91*ease((sin(1.68*time+seed)+.66)*1.61);
    double pitch=.025+.034*power*cos(phase-.5);
    V front=R(heading),side=R(heading+PI*.5);
    V u=front*cos(pitch)+Z(sin(pitch)),up=Z(cos(pitch))-front*sin(pitch);
    V v=side*cos(bankAngle)+up*sin(bankAngle),z=up*cos(bankAngle)-side*sin(bankAngle);
    FHeron bird{mesh,location-Z(.049*power*sin(phase-.43)*size),u*size,v*size,z*size,phase,power};
    bird.draw();
}

V Route(double time,int i){
    const double t=time-i*.605;
    double wave=.32*sin(t*1.23+i*.82)+.192*sin(i*1.78);
    return West+V(7.99-2.47*t+.15*sin(i*4.81),-1.26+.92*sin(t*.94)+.38*i+.36*sin(i*2.76),4.18+.304*i+.335*t+wave);
}
void Flock(Form& f,double t){
    for(int i=0;i<7;i++){
        V p=Route(t,i),d=Route(t+.015,i)-Route(t-.015,i);
        Fly(f,p,atan2(d.Y,d.X),t,i*1.73,1.-.094*sq(sin(i*1.34)),.235*cos(t*.94-i*.55));
    }
}
}
