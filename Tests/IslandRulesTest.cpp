#include "../Source/JinaloxIsland/IslandRules.h"
#include <cassert>
int main(){
 Cape::Progress t;
 for(int i=0;i<4;i++){t.collect(i);t.collect(i);}
 assert(t.stamps==15);
 t.start();t.tick(1,3);assert(t.gate==1);
 for(int i=1;i<=12;i++)t.tick(1,i%12);
 assert(t.gate==-1&&t.best==13);
 for(int i=0;i<360;i++){double a=i*Cape::Pi/180;assert(Cape::hill(155*cos(a),155*sin(a))>0);}
}
