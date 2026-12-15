#include "../Source/JinaloxIsland/LanternTrail.h"
#include <cassert>
#include <iostream>

using namespace Cape;
int main(){
    LanternTrail quest;
    assert(quest.light(Lamps[0])==-1 && !quest.talk(Lamps[2]));
    assert(quest.talk({155.,0.}) && !quest.talk(Post));
    assert(quest.light({0.,0.})==-1);
    for(int i:{2,0,1}){
        Site p=Lamps[i];
        assert(!quest.talk(Post) && !quest.ready());
        assert(quest.next(p)==i && quest.light(p)==i);
        assert(quest.light(p)==-1 && quest.burning(i));
        assert(hill(p.x,p.y)>0 && std::hypot(p.x,p.y)<coast(std::atan2(p.y,p.x))-8.);
        KeepOutOfHarborWalls(p.x,p.y);
        assert(Distance(p,Lamps[i])<1e-6);
    }
    assert(quest.count()==3 && quest.ready() && quest.next(Post)==-1);
    assert(quest.talk(Post) && quest.delivered && !quest.talk(Post));
    assert(SlopeImpulse(2,1)>0 && SlopeImpulse(1,2)<0);
    // Follow the actual approach cues in both directions at walking and board speeds.
    for(double step:{.05,.25,1.12}){
        for(bool home:{false,true}){
            Site here=home?Site{110.,0.}:Site{155.,0.};
            Site goal=home?Post:Lamps[Summit];
            for(int i=0;i<8000 && Distance(here,goal)>Reach;++i){
                auto way=Guide(here,goal);
                double d=Distance(here,way);
                assert(d>0.);
                double scale=std::min(1.,step/d);
                here.x+=(way.x-here.x)*scale;
                here.y+=(way.y-here.y)*scale;
                KeepOutOfHarborWalls(here.x,here.y);
                assert(hill(here.x,here.y)>0.);
            }
            assert(Distance(here,goal)<=Reach);
        }
    }
    for(int fps:{15,30,60,120,144}){
        Descent run;
        run.stage();
        run.ride(3.,false,1,false);
        assert(run.time==0 && run.phase==Heat::Ready);
        for(int i=0;i<fps*20 && run.active();++i){
            const double dy=Flags[run.passed].y-run.pos.y;
            run.ride(1./fps,i==0,dy>.6?1:dy<-.6?-1:0,false);
            assert(std::abs(run.pos.y)<=Lane && hill(run.pos.x,run.pos.y)>0.);
        }
        assert(run.phase==Heat::Finish && run.missed==0 && run.streak==FlagCount);
        const double record=run.best;
        assert(record>5. && record<10. && record==run.score());
        run.stage();
        run.ride(30.,true,0,false);
        assert(run.missed==5 && run.passed==6 && run.best==record);
        assert(run.score()==run.time+10.);
        run.stage();
        run.ride(30.,true,1,true);
        assert(run.missed==6 && run.time>16. && run.pos.y==Lane);
        run.reset();
        assert(!run.active() && run.phase==Heat::Idle && run.best==record);
        std::cout<<fps<<" fps clean run in "<<record<<" seconds\n";
    }
}
