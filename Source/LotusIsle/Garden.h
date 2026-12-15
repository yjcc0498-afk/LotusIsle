#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "RiverTown.h"
#include "World/Routes.h"

// Geometry is authored in metres, x to the right / y inland.
namespace Garden {
using V=FVector;
using C=FLinearColor;
using Mesh=UProceduralMeshComponent;
inline V World(V p){return V(p.Y,p.X,p.Z)*100;}
inline V Z(double h){return V(0,0,h);}
inline V R(double a,double r=1){return V(cos(a)*r,sin(a)*r,0);}
inline C ink(int rgb){return C(((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,1);}
inline C tint(C c,double f){return C(c.R*f,c.G*f,c.B*f,1);}
inline double sat(double v){return FMath::Clamp(v,0.,1.);}
inline double sq(double v){return v*v;}
inline double gap(V a,V b){return V::Dist2D(a,b);}
struct Form {
    TArray<V> points,normals;
    TArray<FColor> colors;
    TArray<int> indices;
    int vert(V p,V n,C c){
        normals.Add(World(n).GetSafeNormal());
        colors.Add(c.ToFColor(false));return points.Add(World(p));
    }
    void tri(int a,int b,int c){indices.Add(a);indices.Add(b);indices.Add(c);}
    void face(V a,V b,V c,V d,C color,double top=1){
        V n=((b-a)^(d-a)).GetSafeNormal();
        int i=vert(a,n,color);vert(b,n,color);vert(c,n,tint(color,top));vert(d,n,tint(color,top));
        tri(i,i+1,i+2);tri(i,i+2,i+3);
    }
    void tube(V a,V b,double r,double end,C col,int k=8){
        V w=(b-a).GetSafeNormal(),u=(FMath::Abs(w.Z)>.9?V(1,0,0):Z(1))^w;
        u.Normalize();V v=w^u;
        int s=points.Num();
        for(int j=0;j<k;j++){
            double t=2*PI*j/k;V n=u*cos(t)+v*sin(t);
            vert(a+n*r,n,tint(col,.85));vert(b+n*end,n,col);
        }
        for(int j=0;j<k;j++){
            int i=s+j*2,h=s+((j+1)%k)*2;
            tri(i,h,h+1);tri(i,h+1,i+1);
        }
        // Give the end caps their own normals and planar UV frames.
        if(k>3){
            int ends=points.Num();
            for(int j=0;j<k;j++){
                double t=2*PI*j/k;V n=u*cos(t)+v*sin(t);
                vert(a+n*r,-w,col);vert(b+n*end,w,col);
            }
            for(int j=1;j<k-1;j++){int i=ends+2*j;tri(ends+1,i+1,i+3);tri(ends,i+2,i);}
        }
    }
    void ball(V p,V d,C col,int k=10,double rough=0,double turn=0){
        int s=points.Num(),m=FMath::Max(4,k/2);
        V u=R(turn),v=R(turn+PI*.5);
        for(int i=0;i<=m;i++){
            double e=PI*(double(i)/m-.5),z=sin(e);
            for(int j=0;j<k;j++){
                V a=R(2*PI*j/k,cos(e));
                V n=u*a.X+v*a.Y+Z(z);
                double b=1+rough*FMath::PerlinNoise3D(p*4+n*1.8);
                V off=(u*(a.X*d.X)+v*(a.Y*d.Y)+Z(z*d.Z))*b;
                V normal=(u*(a.X/d.X)+v*(a.Y/d.Y)+Z(z/d.Z)).GetSafeNormal();
                vert(p+off,normal,tint(col,(.84+.16*z)*b));
                if(i){int l=s+(i-1)*k+j,h=s+(i-1)*k+(j+1)%k;tri(l,h,h+k);tri(l,h+k,l+k);}
            }
        }
    }
    void box(V p,V h,C c,double a=0){
        V x=R(a,h.X),y=R(a+PI/2,h.Y),z=Z(h.Z);
        for(double i:{-1.,1.}){
            V b=x*i,d=y*i;
            face(p+b-d-z,p+b+d-z,p+b+d+z,p+b-d+z,c);
            face(p+d+b-z,p+d-b-z,p+d-b+z,p+d+b+z,c);
            face(p-b-y+z*i,p+b-y+z*i,p+b+y+z*i,p-b+y+z*i,c);
        }
    }
    // Project once per primitive face. The tangent follows increasing U.
    void mapped(Mesh* component,double metres){
        TArray<FVector2D> uv;TArray<FProcMeshTangent> tangents;
        uv.Reserve(points.Num());tangents.Reserve(points.Num());
        for(int i=0;i<points.Num();i++){
            V n=normals[i];V ax=fabs(n.Z)>.61?V(0,1,0):(fabs(n.X)>.71?V(0,1,0):V(1,0,0));
            V tx=(ax-n*(n|ax)).GetSafeNormal();
            V ty=(n^tx).GetSafeNormal();
            V p=points[i]/(100*metres);
            uv.Add(FVector2D(p|ax,p|(fabs(n.Z)>.61?V(-1,0,0):V(0,0,-1))));
            tangents.Add(FProcMeshTangent(tx,((fabs(n.Z)>.61?V(-1,0,0):V(0,0,-1))|ty)<0));
        }
        component->CreateMeshSection(0,points,indices,normals,uv,colors,tangents,false);
    }
    void send(Mesh* m,bool update=false){
        if(update&&m->GetProcMeshSection(0)&&m->GetProcMeshSection(0)->ProcVertexBuffer.Num()==points.Num())
            m->UpdateMeshSection(0,points,normals,{},colors,{});
        else m->CreateMeshSection(0,points,indices,normals,{},colors,{},false);
    }
};
inline const V Hall(0,4,0),Guide(2.4,-4.7,0),Tea(22,1,0),Pier(-10,-10.5,0),Pine(-6.6,4.8,0);
inline const V Herbs[]={V(-3.61,-5.6,0),V(-7.4,-1,0),V(7.1,-3.65,0),V(5.92,2.6,0),V(20.1,2.3,0),V(27.17,1,0)};
inline V bed(int i){return V(21.9+2.*i,-2.76,0);}

// The western islet uses local coordinates relative to the moon gate's terrace.
inline const V West(-43,-8,0),WestPier=West+V(13,-3,0),WestMoor=West+V(16.5,-3,0);
inline const V Chimes[]={West+V(-4.35,1.84,0),West+V(5.84,3.1,0),West+V(-.45,-6.61,0),West+V(0,1.28,0)};
inline double coast(double x,double y){
    return sqrt(sq(x/12.7)+sq(y/10.6))+.026*sin(x*1.4+y*.91)*cos(y*1.6)+.037*sin(.75*x-y*.45);
}
inline double basin(double x,double y){return sqrt(sq((x+7.2)/2.57)+sq((y-2.42)/2.29));}
inline double terrace(double x,double y){
    const double d=coast(x,y);
    const double hill=sat((6.78-sqrt(sq(x)+sq(y-2.7)))/4.45);
    return .67+1.26*hill*hill*(3-2*hill)-1.33*sat((d-.846)/.165)-.88*sat((1.16-basin(x,y))/.37)+.052*sin(2*x+.7*y)*cos(1.42*y);
}
inline bool westValid(V a){
    V q=a-West;double x=q.X,y=q.Y;
    if(x>=9&&x<14.34&&fabs(y+3)<1.03)return true;
    if(coast(x,y)>.887||basin(x,y)<1.04)return false;
    if(y>4.04&&x<-4.38)return false;
    if(fabs(y-2.75)<.52&&fabs(x)>1.58&&fabs(x)<4.38)return false;
    for(V point:{V(5.85,-4.7,.77),V(-7.8,-4.86,.77),V(8.6,1,.71)})
        if(gap(q,point)<point.Z)return false;
    return true;
}

inline double bank(double x,double y){
    if(x<-22)return coast(x-West.X,y-West.Y);
    return FMath::Min(sqrt(sq(x/14)+sq(y/10)),sqrt(sq((x-24)/7.6)+sq((y-1)/7.5)))+.026*sin(1.4*x+y)*cos(y*.84)+.034*sin(x-y*.67);
}
inline double land(double x,double y){
    double e=bank(x,y);
    double mound=2.85*sat((6.45-sqrt(sq(x)+sq(y-4)))/3.55);
    double slope=sat((y+3)/5.1);
    if(y<2.2&&fabs(x)<2.55)mound=FMath::Lerp(mound,2.85*slope,sat((2.55-fabs(x))/.92));
    if(x>20.59&&x<27.21&&y<-1.25&&y>-4.15)return .62;
    return .62-1.4*sat((e-.86)/.2)+mound+.085*sin(x*1.9)*cos(y*2.3)+.07*sin(x-.9*y);
}
inline double height(V p){
    double x=p.X,y=p.Y;
    if(Isles::Wild(Isles::Locate(p)))return Isles::Height(p);
    if(River::Inside(p))return River::Height(p);
    if(x<-22){
        V q=p-West;
        if(q.X>=9&&q.X<=14.62&&fabs(q.Y+3)<1.26)return .79;
        if(gap(q,V(0,2.75,0))<2.72)return 2.035;
        return terrace(q.X,q.Y)+.061;
    }
    if(x>=11.5&&x<=18.5&&fabs(y)<1.32)return .7+.93*sin(PI*(x-11.5)/7);
    if(fabs(x+10)<1.29&&y<=-4.75&&y>=-11.8)return .72;
    if(fabs(x)<1.65&&y>=-3&&y<2.1)return .72+2.85*((int)((y+3)/.34)+.65)/15;
    if(gap(p,Hall)<3.08)return 3.66;
    return land(x,y)+.065;
}
inline V floorAt(V p){p.Z=height(p);return p;}
inline bool valid(V p){
    if(Isles::Wild(Isles::Locate(p)))return Isles::Walkable(p);
    if(River::Inside(p))return River::Walkable(p);
    if(p.X<-22)return westValid(p);
    if(p.X>11.45&&p.X<18.55&&fabs(p.Y)<1.06)return true;
    if(fabs(p.X+10)<1.08&&p.Y<-4.6&&p.Y>-11.53)return true;
    if(bank(p.X,p.Y)>.895)return false;
    for(V q:{V(-5.1,3.5,.88),V(-9,1,.78),V(8,4,.78),V(25.3,3,.88),V(-6,-5,.66),V(6,-5.8,.68),V(20,-2,.56)})
        if(gap(p,q)<q.Z)return false;
    return true;
}
void BuildGarden(Form& island,Form& leaves,Form& roof,Form& lights,Form& soil,Form& timber);
void Flower(Form& f,V root,double size,C col);
void Kitten(Form& f,double phase,double step,double nap,double cuddle,double eat);
}
