#pragma once
#include "Garden.h"

namespace Garden {
void GardenSection(const Form& data,Mesh* mesh,int section,double metres=2.1);
void BuildRepairs(Form& timber,Form& greenery,Form& stone,Form& paper,int rank);
inline constexpr int LotusCount=30;
void FloatingLantern(Form& petals,Form& flame,Form& glints,V at,V towardEye,int index,double seconds,double brightness);
V FloatingLanternPosition(int index,double seconds);
}
