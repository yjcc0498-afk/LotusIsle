#pragma once
#include "Garden.h"
#include "World/IsleWorld.h"

namespace Isles {
using Garden::C;
using Garden::Form;
using Garden::Z;
using Garden::R;
using Garden::ink;
using Garden::floorAt;

struct FScene {
    ERegion region;
    FRandomStream stream;
    TFunctionRef<void(FString,FString,V,V,double,double)> plant;
    Form soil,stone,timber,tile,wall,leaves,lamps,earth,water,shallow,pool,bed;
    TArray<V> lightPoints;
    FScene(ERegion r,decltype(plant) scatter)
        :region(r),stream(8117+int(r)*127),plant(scatter){}
    double Random(double a=0.,double b=1.){return stream.FRandRange(a,b);}
    V P(double x,double y,double h=0.) const {return floorAt(At(region,x,y))+Z(h);}
    V Ground(double x,double y) const {return At(region,x,y,Terrain(region,{x,y,0}));}
    V Point(int i) const {return floorAt(Site(region,i));}
    void Tree(V p,double size,bool blossom=false);
    void Rock(V p,double size,double rise=1.);
    void Green(V p,FString type,double size);
    void Bamboo(V root,double scale);
    void Fir(V root,double scale);
    void Palm(V root,double scale);
    void Maple(V root,double scale);
    void PillarLamp(V base,double size);
    void Lamp(V center,double size,C tint=ink(0xff733e));
    void Beacon(V base,double width,double height);
    void House(V base,double x,double y,double h,C tint,int style);
    void Roof(V base,double x,double y,double h,bool gold=false);
    void Bridge(double y,bool bamboo);
    void Border();
    void Floor();
    void Banks();
    void Woods();
    void Gates();
    void Valley();
    void Wetlands();
    void Lake();
    void Summit();
    void Abbey();
    void Islands();
    void Build();
};

struct FMotion {
    const UIsleWorld& world;
    const UTrailAlbum& book;
    ERegion r;
    V player;
    double t;
    Form body,glow,veil,water,school;
    FMotion(const UIsleWorld& w,V p):world(w),book(*w.Album),r(w.Area),player(p),t(w.Elapsed){}
    V P(double x,double y,double z=0) const{return floorAt(At(r,x,y))+Z(z);}
    V Point(int i) const{return floorAt(Site(r,i));}
    void Animals();
    void Wheel();
    void Weather();
    void Deer(V p,double angle,double scale,double walk,bool spirit,double bow);
    void Butterfly(V p,double angle,double size,int variant);
    void Whale(V p,double heading);
    void Cat(V p,double heading);
    void Turtle(V p,double heading);
    void Instruments();
    void Events();
};
void Souvenir(Form& f,Form& light,ERegion r,V at,double t,double s=1.);
}
