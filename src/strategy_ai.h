// Included by ai.cpp. These inputs are frozen at deployment and on resume.
// Each wing keeps a distinct seat. Opposing leads can switch to a strategy
// when a signature pair has earned a strong result in the recent journals.
Strategy commanderStrategy(const Game& g,int side,int wing){
    if(g.career.enabled&&!wing){
        switch(rivalAt(g.career.rival,side)){
        case Vale:return Strategy::AirMarshal;
        case Ibis:return Strategy::Admiral;
        case Orin:return Strategy::Fortress;
        }
    }
    int seat=g.seat(side,wing);
    int choice=(g.nav.seed+int(g.nav.id)+seat+7)%8;
    if(!wing&&side){
        auto& wins=g.botStyle.lessons[side];
        constexpr Kind partners[]={Vanguard,Tank,Ship,Bomber,Fortress,GhostSub,Jet,Gunship};
        static_assert(std::size(partners)==std::size(doctrines));
        auto score=[&](int i){return wins[doctrines[i].unit]+wins[partners[i]];};
        int best=max(110,score(choice)+25);
        for(int i=0;i<int(std::size(doctrines));++i)if(score(i)>best){
            choice=i;best=score(i);
        }
    }
    return Strategy(choice);
}
static Kind strategySite(Strategy plan,const std::array<int,MeshCount>& sites){
    if(!sites[Factory]||sites[Mine]<2)return MeshCount;
    Kind target=doctrines[int(plan)].investment;
    return sites[target]<(target==Mine?3:1)?target:MeshCount;
}

// Public influence, objective ownership and geography are available without
// scouting. The existing planner still handles reachability and overcommitment.
static int priorityAt(const Game& g,Strategy plan,const Entity& u,const Beacon& b,int rivals,V home){
    bool own=b.owner==u.side,enemy=b.owner>=0&&!own;
    if(enemy&&g.ceasefire(b.owner,u.side))return -100;
    switch(plan){
    case Strategy::Industrialist:return dist(home,b.p)<45*g.nav.scale&&!own?28:0;
    case Strategy::Aggressor:return enemy?48:0;
    case Strategy::Admiral:return g.nav.island(b.p)&&!own?45:u.type().domain==Sea&&rivals?22:0;
    case Strategy::AirMarshal:return u.plane()&&rivals?50:0;
    case Strategy::Fortress:return own&&rivals?68:0;
    case Strategy::Saboteur:return enemy&&rivals<=2?44:0;
    case Strategy::Opportunist:return !own&&!rivals?54:0;
    case Strategy::Strategist:return rivals&&abs(rivals-b.weight[u.side])<=2?56:0;
    }
    return 0;
}

// A confirmed target can interrupt a normal march. Losing contact leaves
// the same last known position as any human-issued attack.
static bool raidInfrastructure(Game& g,Entity& u,Strategy plan){
    if(plan!=Strategy::Saboteur||u.k!=Mole||u.orders.size()>1||u.partner||u.wave)return false;
    Entity* target=nullptr;
    float best=70*70;
    for(auto& e:g.all){
        if(e.side==u.side||g.seen(e,u.side)!=2||!e.up()||!g.canHit(u,e))continue;
        if(e.k!=Power&&e.k!=Radar&&e.k!=Core&&e.k!=Jammer)continue;
        float d=sq(e.p-u.p);
        if(d<best&&g.access(u.k,u.p,e.p,u.type().range)==Access::Direct){
            best=d;target=&e;
        }
    }
    return target&&g.command(u,target->p,false,target->id);
}
