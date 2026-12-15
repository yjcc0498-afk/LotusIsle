#pragma once
#include "Garden.h"
#include <initializer_list>

namespace AnimalArt {
using namespace Garden;

struct FSection {
    V center;
    double width,depth;
};

// Continuous cross sections preserve a curved silhouette without overlapping
// spheres. The local frame follows each joint and normals include the taper.
inline void Sweep(Form& mesh,std::initializer_list<FSection> sections,V lateral,
                  C upper,C lower,int sides=10){
    const FSection* path=sections.begin();
    const int count=int(sections.size());
    if(count<2)return;
    const int first=mesh.points.Num();
    V previousAcross=V::ZeroVector;
    for(int i=0;i<count;i++){
        const int before=FMath::Max(0,i-1),after=FMath::Min(count-1,i+1);
        V span=path[after].center-path[before].center;
        const double length=FMath::Max(.0001,span.Size());
        V tangent=span/length;
        V across=(lateral-tangent*(lateral|tangent)).GetSafeNormal();
        if(across.IsNearlyZero())across=(Z(1)^tangent).GetSafeNormal();
        if(across.IsNearlyZero())across=V(1,0,0);
        V up=(tangent^across).GetSafeNormal();
        if((!i&&up.Z<0)||(i&&(previousAcross|across)<0)){across=-across;up=-up;}
        previousAcross=across;
        const double dw=(path[after].width-path[before].width)/length;
        const double dh=(path[after].depth-path[before].depth)/length;
        for(int j=0;j<sides;j++){
            const double a=2.*PI*j/sides,c=cos(a),s=sin(a);
            V n=across*(c/FMath::Max(.001,path[i].width))+
                up*(s/FMath::Max(.001,path[i].depth));
            n-=tangent*(c*c*dw/FMath::Max(.001,path[i].width)+
                         s*s*dh/FMath::Max(.001,path[i].depth));
            mesh.vert(path[i].center+across*(c*path[i].width)+up*(s*path[i].depth),
                      n.GetSafeNormal(),FMath::Lerp(lower,upper,float(sat(.5+.5*s))));
            if(i){
                const int k=first+i*sides+j,l=first+i*sides+(j+1)%sides;
                mesh.tri(k-sides,l-sides,l);mesh.tri(k-sides,l,k);
            }
        }
    }
}

inline void Joint(Form& mesh,V root,V bend,V tip,double radius,double end,C coat,int sides=8){
    mesh.tube(root,bend,radius,radius*.69,coat,sides);
    mesh.ball(bend,V(radius*.73),coat,sides);
    mesh.tube(bend,tip,radius*.69,end,coat,sides);
}

// Small surface markings and joined curves have buried ends and need no caps.
inline void UncappedTube(Form& mesh,V a,V b,double radius,double end,C color,int sides=5){
    const V direction=(b-a).GetSafeNormal();
    V across=((fabs(direction.Z)>.9?V(1,0,0):Z(1))^direction).GetSafeNormal();
    const V up=direction^across;
    const int first=mesh.points.Num();
    for(int i=0;i<sides;i++){
        const double angle=2.*PI*i/sides;
        const V normal=across*cos(angle)+up*sin(angle);
        mesh.vert(a+normal*radius,normal,color);mesh.vert(b+normal*end,normal,color);
    }
    for(int i=0;i<sides;i++){
        const int a0=first+2*i,b0=first+2*((i+1)%sides);
        mesh.tri(a0,b0,b0+1);mesh.tri(a0,b0+1,a0+1);
    }
}

inline void Loop(Form& mesh,V center,V right,V up,double width,double height,
                 double thickness,C color,int segments=16,int sides=5){
    const V axis=(right^up).GetSafeNormal();
    const int first=mesh.points.Num();
    for(int i=0;i<segments;i++){
        const double angle=2.*PI*i/segments,c=cos(angle),s=sin(angle);
        const V ring=center+right*(width*c)+up*(height*s);
        const V radial=(right*(c/width)+up*(s/height)).GetSafeNormal();
        for(int j=0;j<sides;j++){
            const double around=2.*PI*j/sides;
            const V normal=radial*cos(around)+axis*sin(around);
            mesh.vert(ring+normal*thickness,normal,color);
            const int a=first+i*sides+j,b=first+i*sides+(j+1)%sides;
            const int c0=first+((i+1)%segments)*sides+j,d=first+((i+1)%segments)*sides+(j+1)%sides;
            mesh.tri(a,c0,d);mesh.tri(a,d,b);
        }
    }
}

// One fixed topology supports awake eyes, slow blinks and sleeping expressions.
inline void Eye(Form& mesh,V center,V facing,double size,double openness,
                C iris,C rim,C highlight){
    openness=FMath::Clamp(openness,.035,1.);
    const double angle=atan2(facing.Y,facing.X)-PI*.5;
    mesh.ball(center,V(size*1.16,size*.57,size*1.22),rim,8,0,angle);
    mesh.ball(center+facing*(size*.34),V(size*.9,size*.46,size*openness),iris,8,0,angle);
    mesh.ball(center+facing*(size*.69)+Z(size*.29*openness),
              V(size*.22,size*.18,size*.22*openness),highlight,5,0,angle);
}

inline void Triangle(Form& mesh,V a,V b,V c,C color){
    const V normal=((b-a)^(c-a)).GetSafeNormal();
    const int first=mesh.vert(a,normal,color);
    mesh.vert(b,normal,color);mesh.vert(c,normal,color);
    mesh.tri(first,first+1,first+2);
}
}
