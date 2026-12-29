// Included by ai.cpp inside namespace riven. Only fully identified contacts
// enter this report. Never infer their continued existence from hidden entities.
struct Opposition {
    int aircraft=0,subs=0,armor=0,siege=0,fleet=0,bunkers=0,offshore=0,light=0;
    std::array<int,MeshCount> known{},water{};

    void observe(const Game& g,const Entity& e){
        if(!trainedUnit(e.k)&&e.k!=Flak&&e.k!=Turret&&e.k!=ShieldHub)return;
        ++known[e.k];
        if(g.targetClass(e)==OnWater)++water[e.k];
        if(e.experimental&&(e.k==Arty||e.k==Tank))++siege;
    }
    void remember(Game& g,int side){
        auto& memory=g.recon[side];
        int window=ticksPerSecond*(g.difficulty==Difficulty::Hard?45:g.difficulty==Difficulty::Medium?30:15);
        for(int i=0;i<MeshCount;++i){
            int age=g.ticks-memory.seenAt[i];
            if(known[i]){
                memory.count[i]=known[i];memory.water[i]=water[i];memory.seenAt[i]=g.ticks;
            }else if(age>=window){
                memory.count[i]=memory.water[i]=memory.seenAt[i]=0;
            }
            // Old reports affect search effort only. Never copy a historical
            // count or target class into today's production decisions.
        }
        for(int i=0;i<MeshCount;++i)if(known[i]){
            if(spec[i].domain==Air)aircraft+=known[i];
            if(submarine(Kind(i)))subs+=known[i];
        }
        aircraft+=known[Tempest]*2+known[Swarm];
        armor=known[Tank]+known[Vanguard]+known[Arty]+known[Behemoth]*3+known[Fortress]+siege*2;
        // Hover units change target class when they cross a shoreline.
        armor+=3*(known[Leviathan]-water[Leviathan])+known[LandingShip]-water[LandingShip];
        fleet=known[Boat]+known[Cruiser]+known[Ship]*2+water[LandingShip]+water[Leviathan]*3;
        offshore=water[Turret]+water[ShieldHub]+water[Flak];
        bunkers=known[Turret]+known[ShieldHub]+known[Flak]+known[Fortress]-offshore;
        for(Kind k:{Raider,Truck,Mole,Sweeper})light+=known[k]-water[k];
    }
    // Easy waits for a concentration of similar troops. Higher difficulties
    // have both a shorter decision interval and a lower evidence threshold.
    int threshold(Difficulty level)const{
        return level==Difficulty::Hard?1:level==Difficulty::Medium?2:4;
    }
    Kind missingLine(const Game& g,const std::array<int,MeshCount>& sites)const{
        int n=threshold(g.difficulty);
        if(!sites[Factory]&&(aircraft>=n||(sites[Mine]>=2&&armor+subs+bunkers+fleet>=n)))return Factory;
        if(aircraft>=n+1&&!sites[Flak])return Flak;
        if((subs>=n||known[Mole]>=n)&&!sites[Yard])return Yard;
        if((armor>=n||siege||aircraft>=n||subs>=n)&&!sites[Field])return Field;
        if((fleet>=n||offshore>=n)&&!sites[Yard])return Yard;
        if((fleet>=n||bunkers+offshore>=n)&&!sites[Core])return Core;
        if(subs>=n&&!sites[Radar])return Radar;
        return MeshCount;
    }
};

// Once the first income and capture line are secure, back a successful
// branch before an enemy appears. Do not let an unplaceable yard stall
// ordinary development. Live defense remains the first priority.
static Kind investment(const Game& g,int side,const std::array<int,MeshCount>& sites){
    if(!sites[Factory]||sites[Mine]<2||sites[Field]||sites[Yard]||g.difficulty==Difficulty::Easy)return MeshCount;
    const auto& earned=g.botStyle.lessons[side];
    int air=0,sea=0;
    for(Kind k:{Jet,Gunship,Bomber,Phantom,Swarm,Eclipse})air+=earned[k];
    for(Kind k:{Boat,Cruiser,Ship,Sub,Kraken,GhostSub})sea+=earned[k];
    if(!air&&!sea)return MeshCount;
    return sea>air?Yard:Field;
}

// Interpret a saved build order as goals. Count foundations as commitments.
// Ignore hostile coordinates and substitute each commander's own build grid.
static Kind nextOpening(const Game& g,const std::array<int,MeshCount>& sites){
    if(g.time*g.rate()>180||g.botStyle.opening.empty())return MeshCount;
    std::array<int,MeshCount> wanted{};
    for(Kind k:g.botStyle.opening){
        if(k<Mine||k>ShieldHub)continue;
        if(++wanted[k]<=sites[k])continue;
        if(!sites[Mine]&&k!=Power)return Mine;
        // Never delay the first capturing units for a giant economy stamp.
        if(!sites[Factory]&&sites[Mine]>=3&&sites[Power]>=1)return Factory;
        if(sites[Mine]<2&&(k==Core||k==ShieldHub))return Mine;
        return k;
    }
    return MeshCount;
}
static int openingCrew(const Game& g){
    if(g.time*g.rate()>180)return 0;
    return min(4,int(std::count(g.botStyle.opening.begin(),g.botStyle.opening.end(),Engineer)));
}
static int rallyBias(const Game& g,const Entity& u,V target,V home){
    if(!g.botStyle.rally||g.time*g.rate()>180||u.plane())return 0;
    if(g.botStyle.rally==2)return max(0,35-int(dist(g.nav.middle,target)/g.nav.scale));
    return max(0,30-int(dist(home,target)/g.nav.scale));
}
static Stance marchingStance(const Game& g,const Entity& u){
    if(g.botStyle.stance>=0&&u.type().damage)return Stance(g.botStyle.stance);
    return u.type().damage?Stance::Attack:Stance::Balanced;
}

// Use the player's early upgrade priorities only at the normal investment
// decision. Leave project funding and emergency resources intact.
static bool learnedUpgrade(Game& g,int side,int wing,float reserve){
    const auto& team=g.team[side];
    for(auto goal:g.botStyle.upgrades)for(auto& e:g.all){
        if(e.side!=side||e.wing!=wing||e.k!=goal.kind||!e.up()||e.experimental||e.upgradePending||
           e.tier>=goal.tier||(e.tier==2&&g.difficulty!=Difficulty::Hard)||
           team.metal<reserve+e.upgradeCost()||(g.career.enabled&&team.crystals<crystalCost(e)))continue;
        if(g.upgrade(e,wing!=0).empty())return true;
    }
    return false;
}
