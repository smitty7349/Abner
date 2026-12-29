#include "academy.h"

namespace riven {
static constexpr Brief foundation{
    "Get the grid online",
    "Engineers turn ore deposits into income. Reactors give the army power to keep training.",
    "Press H then 1 to train a hover engineer. Select the engineer with E when it arrives.",
    "Your income and capacity grew. Build extractors near home first, then protect distant deposits."
};
static constexpr Brief commandLessons[]={
    {"Fill the production line",
     "A ground factory can fill gaps while you command the front. Each tank draws two power.",
     "Build a factory with B, 3, Enter. Once complete, press Z, 2, 2 to train two tanks.",
     "Training runs one unit at a time per factory. Extra factories can share the waiting orders."},
    {"Restore a damaged reactor",
     "An upgrade repairs a building and increases output. Your damaged reactor needs both.",
     "Press H then Ctrl+U for HQ tier 2. Select the damaged reactor and press Ctrl+U again.",
     "The reactor now supplies 18 power. Tier 3 upgrades need a tier 3 HQ and a Tech Core."},
    {"Move as one",
     "A mixed group keeps flak with your armor. Change formation to spread the line on the approach.",
     "Tab selects the squad. Save with Ctrl+1. Press F, Right, then F. Right-click the gold ring.",
     "You can recall these units with 1 and send them to another objective without finding each one."},
    {"Delegate repairs",
     "An unattended repair can save a frontline factory. Officers only assign idle helpers.",
     "Press F, then R to enable repairs. Press F again and watch the engineer restore the factory.",
     "Free engineers repair nearby structures. Leave assistance on and avoid pairing your helper."},
    {"Divide the work",
     "Two engineers can claim the closest posts together. Hover units can reach banks tanks cannot.",
     "Press Ctrl+E to select both engineers. Press J, 2, then N to capture two nearby posts.",
     "You secured two posts. Send guards to protect those engineers if the rival pushes back."},
    {"Win Riven Sound",
     "Face a live Easy commander in a ten-minute Blitz. Both sides start with just a fixed HQ.",
     "Build your own base. Hold more posts to drain the rival's points. Lead at time or empty their score.",
     "You won without coaching. Take those decisions into the campaign or try a tougher opponent."}
};
static constexpr Brief experimentalLessons[]={
    {"Spot a target for Skyfall",
     "Skyfall can reach a distant turret but needs a spotter. Its shells take three seconds to land.",
     "Right-click the gold ring with the selected interceptor. Watch Skyfall fire as the turret appears.",
     "The shell hits the marked ground. Move away from the warning circle to evade a hostile barrage."},
    {"Guard the line with Bastion",
     "A gunship targets your factory. Bastion cannot hit aircraft, but its shield can save the base.",
     "Right-click the marked factory. Get Bastion within ten units before the gunship destroys it.",
     "The shield caught the attack. Send flak with Bastion so aircraft cannot wear it down."}
};
static_assert(std::size(syllabus)==std::size(academyUnits)+13+std::size(experimentalLessons));
static_assert(syllabus[Academy::count-1]==29);
const Brief& Academy::brief()const{
    if(!id())return foundation;
    if(id()>=42)return experimentalLessons[id()-42];
    if(unitDrill())return unitBrief(unit());
    if(id()<24)return supportBrief(id());
    return commandLessons[id()-24];
}
string Academy::instruction(Game& g)const{
    if(id()==42&&drill.phase)return "Skyfall has fired. The marked ground will take the hit in three seconds.";
    if(unit()==Sub&&!g.get(drill.enemy))return "The cruiser is down. Press F9 to repair your submarine.";
    if(auto* lead=g.get(drill.player);lead&&unitDrill()){
        switch(unit()){
        case Vanguard:
            if(lead->abilityUntil>g.ticks)return "Slam landed. Armor is reinforced for four seconds. Keep fighting both raiders.";
            break;
        case Mole:
            if(lead->abilityUntil>g.ticks)return "Burrowed. Stay on target. The first hit disables the turret for six seconds.";
            break;
        case Salvager:
            if(!lead->orders.empty()&&lead->orders.front().recover==drill.extra){
                int left=Recovery::restoreTicks-lead->orders.front().workTicks;
                if(left<=0)return "Rebuild paused. Free two power to bring your tank online.";
                if(left==Recovery::restoreTicks)return "Rebuild ordered. The crawler starts work within ten units of the wreck.";
                return "Rebuilding the tank. Keep the crawler in range. "+std::to_string((left+ticksPerSecond-1)/ticksPerSecond)+"s remaining.";
            }
            break;
        case Fortress:
            if(auto* factory=g.get(drill.ally);factory&&dist(lead->p,factory->p)<=lead->shieldReach())
                return lead->deployed?"Shield online. Watch the next shot hit the field.":"Stay still for two seconds to deploy the shield and guns.";
            break;
        case Ferry:case LandingShip:
            if(g.armies[0].landings)return "Troops ashore. Keep them inside the capture ring until C turns cyan.";
            if(lead->dropBeacon==2)return "Crossing to C. Your transport will unload the squad on dry land.";
            break;
        case Sweeper:
            if(g.pulses.size()==1)return "One mine cleared. Continue to the gold ring to disarm the second.";
            break;
        case Phantom:
            if(lead->abilityUntil>g.ticks)return "Cloak active. Stay on the gun until the second strike lands.";
            break;
        case Valkyrie:
            if(lead->fetch)return "Truck aboard. Let the Valkyrie deliver it to the depot and return to the tank.";
            if(lead->abilityReady>g.ticks)return "Truck safe. Keep the Valkyrie by the tank until it reaches full health.";
            break;
        case Eclipse:
            if(drill.phase)return "Recon interrupted. Stay in range for the follow-up beam.";
            break;
        default:break;
        }
    }
    if(id()==19&&drill.phase)return "Press Ctrl+V. Right-click the detected submarine to protect the yard.";
    if(!id()||id()==24){
        Kind needed=id()==24?Factory:g.find(0,Mine)?Power:Mine;
        if(auto* site=g.find(0,needed,false);site&&!site->up()){
            return g.siteBuilder(*site)?string("Building ")+site->title()+". Let the engineer finish.":
                string("Press E, then right-click the unfinished ")+site->title()+" to resume construction.";
        }
    }
    if(id()==0){
        if(!g.find(0,Engineer))return g.find(0,HQ)&&!g.find(0,HQ)->queue.empty()?"Training your engineer. When ready, press E to select it.":brief().action;
        if(!g.find(0,Mine))return "Press E, B, 1, Enter to build an extractor on nearby ore. Wait for completion.";
        return "Press E, B, 2, Enter to build a reactor. Watch the power capacity rise.";
    }
    if(id()==24&&g.find(0,Factory))return "Press Z then 2 twice for two tanks. Let both roll out. Watch the queue countdown.";
    if(id()==25&&g.team[0].hqTier>=2)return "Select the reactor inside the gold ring. Press Ctrl+U for tier 2.";
    if(id()==26&&drill.phase)return "Send group 1 to the gold ring. Keep at least two members together there.";
    if(id()==27&&g.officer.repairs)return "Repairs are on. Leave the engineer idle until the factory is fully repaired.";
    if(id()==28&&g.team[0].held)return "One post secured. Hold both posts at once to finish.";
    return brief().action;
}
void Academy::setup(Game& g){
    drill={};xp=0;
    if(id()==29){g.bots[1]=true;drill.player=g.find(0,HQ)->id;drill.target=g.nav.home(0);return;}
    g.team[0].metal=8000;
    if(id()>=42){
        bool siege=id()==42;
        auto& unit=g.add(0,siege?Arty:Tank,{58,100});
        unit.experimental=true;unit.tier=3;unit.hp=unit.type().hp;unit.shield=unit.shieldLimit();
        drill.player=unit.id;
        g.add(0,Power,{19,108}).tier=3;g.add(0,Power,{31,111}).tier=3;
        if(siege){
            drill.ally=g.add(0,Jet,{62,102}).id;
            drill.enemy=g.add(1,Turret,{115,100}).id;
            drill.target={99,100};
        }else{
            auto& guard=g.add(0,Factory,{82,100});
            auto& rival=g.add(1,Gunship,{91,100});
            drill.ally=guard.id;drill.enemy=rival.id;drill.target=guard.p;
            g.scan();g.command(rival,guard.p,false,guard.id);
        }
        g.economy();g.scan();
        for(auto& e:g.all)g.clearGround(e);
        return;
    }
    if(unitDrill()){startDrill(g,unit(),drill);return;}
    if(id()>=17&&id()<24){startSupport(g,id(),drill);return;}
    auto& d=drill;
    d.player=g.find(0,HQ)->id;
    d.target=g.seams.front();
    if(id()==24){
        g.add(0,Power,{20,108});d.player=g.add(0,Engineer,{36,100}).id;d.target={44,100};
    }else if(id()==25){
        d.target={44,100};auto& reactor=g.add(0,Power,d.target);
        reactor.hp=94;d.ally=reactor.id;
    }else if(id()==26){
        d.player=g.add(0,Tank,{50,103}).id;d.ally=g.add(0,Tank,{50,98}).id;
        d.extra=g.add(0,Truck,{49,100}).id;d.target={72,100};
        d.enemy=g.add(1,Gunship,{76,100}).id;
    }else if(id()==27){
        d.target={48,100};auto& site=g.add(0,Factory,d.target);
        site.hp=site.type().hp-75;d.ally=site.id;
        d.player=g.add(0,Engineer,{35,99}).id;
    }else if(id()==28){
        d.player=g.add(0,Engineer,{38,100}).id;
        d.ally=g.add(0,Engineer,{44,94}).id;d.target=g.beacons[0].p;
    }
    g.economy();g.scan();
    for(auto& e:g.all)g.clearGround(e);
}
int Academy::result(Game& g,const vector<int>& group){
    if(g.winner>=0)return id()==29&&g.winner==0?1:-1;
    if(id()==29)return 0;
    if(id()>=42){
        auto* unit=g.get(drill.player);auto* ally=g.get(drill.ally);
        if(!unit||!ally)return -1;
        if(id()==43)return ally->absorbed>0&&unit->shield<unit->shieldLimit()&&dist(unit->p,ally->p)<=unit->shieldReach();
        for(const auto& shot:g.barrages)if(shot.source==unit->id)drill.phase=1;
        return drill.phase&&!g.get(drill.enemy);
    }
    if(unitDrill())return stepDrill(g,unit(),drill);
    if(id()>=17&&id()<24)return stepSupport(g,id(),drill);
    if(!id())return g.find(0,Engineer)&&g.find(0,Mine)&&g.find(0,Power);
    if(id()==24)return g.armies[0].trained[Tank]>=2;
    if(id()==25){auto* e=g.get(drill.ally);return e?e->tier>=2:-1;}
    if(id()==26){
        int near=0,living=0;
        for(int n:{drill.player,drill.ally,drill.extra})if(auto* u=g.get(n)){
            ++living;
            if(dist(u->p,drill.target)<8&&std::find(group.begin(),group.end(),n)!=group.end())++near;
        }
        if(group.size()>=2&&g.officer.formation!=0)drill.phase=1;
        if(living<2)return -1;
        return drill.phase&&near>=2&&!g.get(drill.enemy);
    }
    if(id()==27){
        auto* f=g.get(drill.ally);
        return f?g.officer.repairs&&f->hp>=f->type().hp:-1;
    }
    return g.team[0].held>=2;
}
}
