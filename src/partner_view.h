// The map and public ore seams are reconstructed from the seed and rule set.
// Only an owner's private bank, queue and passengers are sent to that player.
static void writePrivateUnit(std::ostream& o,const Game& g,const Entity& u){
    o<<' '<<u.reboot<<' '<<u.upgradePending<<' '<<u.built<<' '<<int(u.job)<<' '<<u.loading<<' '<<u.hasDrop
     <<' '<<g.cargoCount(u,true)<<' '<<u.queue.size();
    for(auto& q:u.queue){
        o<<' '<<int(q.kind)<<' '<<q.experimental<<' '<<q.cargo.size();
        for(auto k:q.cargo)o<<' '<<int(k);
    }
}
static bool readPrivateUnit(std::istream& s,Entity& u,int& passengers){
    int job,jobs;
    if(!(s>>u.reboot>>u.upgradePending>>u.built>>job>>u.loading>>u.hasDrop>>passengers>>jobs)||
       !(u.reboot>=0&&u.reboot<=10000&&u.built>=-1&&u.built<=10000)||
       job<0||job>int(Job::Tech)||passengers<0||passengers>u.seats()||
       jobs<0||jobs>30||(jobs&&!producer(u.k)))return false;
    u.job=Job(job);
    for(int i=0;i<jobs;++i){
        int kind,count;
        bool experimental;
        if(!(s>>kind>>experimental>>count)||kind<0||kind>=MeshCount||!trainedUnit(Kind(kind))||
           (experimental&&kind!=Tank&&kind!=Arty)||count<0||count>transportSeats(Kind(kind)))return false;
        if(experimental!=u.experimental)return false;
        bool offered=false;
        for(int j=0;j<slotsFor(u.k);++j)if(product(u.k,j)==kind)offered=true;
        if(!offered||(count&&!loadsTransport(u.k,Kind(kind))))return false;
        Cargo cargo;
        for(int j=0;j<count;++j){
            int k;
            if(!(s>>k)||k<0||k>=MeshCount||!passengerKind(Kind(k)))return false;
            cargo.push_back(Kind(k));
        }
        if(count&&!validCargo(Kind(kind),cargo))return false;
        u.queue.push_back({Kind(kind),u.id,false,0,count>0,0,cargo,experimental});
    }
    return true;
}
static string allyView(const Game& g,const Partner& room){
    const auto& w=*room.wire;
    int viewer=room.duel?1:0;
    std::ostringstream o;
    auto& r=g.rules;
    o<<std::setprecision(9)<<"V "<<int(g.nav.id)<<' '<<g.nav.seed<<' '<<g.nav.colossal<<' '<<int(g.mode)<<' '<<g.lineup()
     <<' '<<g.stationary<<' '<<r.minutes<<' '<<r.points<<' '<<r.recovery<<' '<<r.metal<<' '<<r.pace<<' '<<r.outposts
     <<' '<<g.ticks<<' '<<g.winner<<' '<<std::quoted(g.winner>=0?g.result:string{})
     <<' '<<room.ready[0]<<' '<<room.ready[1]
     <<' '<<w.serial<<' '<<w.reply.accepted<<' '<<std::quoted(w.reply.feedback);
    for(int i=0;i<g.players;++i){
        const auto& t=g.team[i];
        o<<' '<<t.points<<' '<<t.hillTicks<<' '<<t.outpostTicks<<' '<<t.held;
    }
    const auto& t=g.team[viewer];
    o<<' '<<t.metal<<' '<<t.income<<' '<<t.cap<<' '<<t.load<<' '<<t.reserved<<' '<<t.units
     <<' '<<t.coreTier<<' '<<t.hqTier<<' '<<t.crystals<<' '<<t.biomass<<' '<<t.rareEarths
     <<' '<<t.advancedPower<<' '<<t.powerWait<<' '<<g.beacons.size();
    for(auto& b:g.beacons)o<<' '<<b.p.x<<' '<<b.p.z<<' '<<b.owner<<' '<<b.contested<<' '<<b.claim<<' '<<b.claimant;
    for(auto& u:g.all)if(u.active()&&(u.side==viewer||g.seen(u,viewer)==2)){
        o<<' '<<u.id<<' '<<u.side<<' '<<int(u.k)<<' '<<u.p.x<<' '<<u.p.z<<' '<<u.face<<' '<<u.hp
         <<' '<<u.progress<<' '<<u.tier<<' '<<u.experimental<<' '<<u.moving<<' '<<u.fixed<<' '<<u.wet;
        if(u.side==viewer)writePrivateUnit(o,g,u);
    }
    // Player zero owns the host's remembered clearing flags. Never use
    // them for a rival's fog. Only reveal local changes to duel guests.
    auto surveyed=[&](V p){
        if(!viewer)return g.cover[g.nav.cell(p)].cleared;
        for(auto& e:g.all)if(e.side==viewer&&e.up()&&sq(e.p-p)<225)return true;
        return false;
    };
    o<<" 0 "<<g.career.weatherMode()<<' '<<g.career.lightMode<<' '<<g.field.spans.size();
    for(auto& b:g.field.spans)o<<' '<<b.a.x<<' '<<b.a.z<<' '<<b.b.x<<' '<<b.b.z<<' '<<b.hp<<' '<<b.until;
    for(auto& scar:g.field.scars)if(surveyed(scar.p))o<<" S "<<scar.p.x<<' '<<scar.p.z<<' '<<scar.radius;
    for(auto& f:g.field.flames)if(surveyed(g.nav.pos(f.cell)))o<<" F "<<f.cell<<' '<<f.until;
    int shots=0;
    for(auto& f:g.fx)if(f.side==viewer&&shots++<512)
        o<<" E "<<f.a.x<<' '<<f.a.z<<' '<<f.b.x<<' '<<f.b.z<<' '<<f.y1<<' '<<f.y2
         <<' '<<f.time<<' '<<f.ttl<<' '<<f.burst<<' '<<f.nuclear;
    o<<" X\n";
    return o.str();
}
static bool readAllyView(Game& dest,std::istringstream& s,Partner& room){
    int map,seed,mode,lineup,tick,winner,count;
    MatchRules r{};
    bool big,fixed;
    std::array<bool,2> ready{};
    unsigned serial;
    string result;
    PartnerReply reply;
    if(!(s>>map>>seed>>big>>mode>>lineup>>fixed>>r.minutes>>r.points>>r.recovery>>r.metal>>r.pace>>r.outposts
            >>tick>>winner>>std::quoted(result)>>ready[0]>>ready[1]>>serial>>reply.accepted>>std::quoted(reply.feedback))||
       result.size()>128||result.find_first_of("\r\n")!=string::npos||(winner<0&&!result.empty())||
       map<0||map>=mapCount||seed<0||seed>999999||mode<0||mode>int(MatchMode::Frontier)||
       lineup<0||lineup>6||tick<0||tick>10000000||reply.accepted<0||reply.accepted>128||
       reply.feedback.size()>256||reply.feedback.find_first_of("\r\n")!=string::npos||
       battlefields[map].frontier!=(mode==int(MatchMode::Frontier))||
       (lineup&&mode!=int(MatchMode::Frontier))||(lineup>3&&!big)||(room.duel&&lineup)||
       (big&&!battlefields[map].frontier)||!validRules(MatchMode(mode),r))return false;

    // Stage a first packet separately. A bad view cannot replace the
    // local menu's map or leave a partially initialized opponent behind.
    std::unique_ptr<Game> initial;
    if(!room.received){
        initial=std::make_unique<Game>();
        initial->nav.load(MapId(map),seed,big);initial->lineup(lineup);
        initial->stationary=fixed;
        initial->reset(MatchMode(mode),r);
        if(room.duel)initial->bots[1]=false;
    }
    auto& g=initial?*initial:dest;
    if(int(g.nav.id)!=map||g.nav.seed!=seed||g.nav.colossal!=big||g.lineup()!=lineup||
       int(g.mode)!=mode||tick<g.ticks||g.stationary!=fixed||winner< -1||winner>maxSides)return false;
    int viewer=room.seat();
    auto valid=[&](V p){return p.x>=0&&p.x<=g.nav.W&&p.z>=0&&p.z<=g.nav.H;};
    std::array<Side,maxSides> team{};
    for(int i=0;i<g.players;++i){
        auto& t=team[i];
        if(!(s>>t.points>>t.hillTicks>>t.outpostTicks>>t.held)||!(t.points>=0&&t.points<=10000)||
           t.hillTicks<0||t.hillTicks>10000000||t.outpostTicks<0||t.outpostTicks>400000000||
           t.held<0||t.held>maxOutposts)return false;
        t.byOutpost.resize(r.outposts);
    }
    auto& t=team[viewer];
    if(!(s>>t.metal>>t.income>>t.cap>>t.load>>t.reserved>>t.units>>t.coreTier>>t.hqTier>>
         t.crystals>>t.biomass>>t.rareEarths>>t.advancedPower>>t.powerWait>>count)||
       !(t.metal>=0&&t.metal<=1.e8f&&t.income>=0&&t.income<=1.e7f)||t.units<0||t.units>1000000||
       t.cap<0||t.cap>1000000||t.load<0||t.load>1000000||t.reserved<0||t.reserved>1000000||
       t.coreTier<0||t.coreTier>3||t.hqTier<0||t.hqTier>3||count<1||count>maxOutposts)return false;
    t.core=t.coreTier>0;
    vector<Beacon> sites(count);
    for(auto& b:sites)if(!(s>>b.p.x>>b.p.z>>b.owner>>b.contested>>b.claim>>b.claimant)||
        !valid(b.p)||b.owner< -1||b.owner>=g.players||!(fabsf(b.claim)<=1)||
        b.claimant< -1||b.claimant>=g.players)return false;
    std::deque<Entity> army;
    std::unordered_map<int,int> loads;
    int last=0,id;
    while(true){
        if(!(s>>id))return false;
        if(!id)break;
        int k;
        Entity e{};
        if(id<=last||id>100000000||army.size()>=32768||
           !(s>>e.side>>k>>e.p.x>>e.p.z>>e.face>>e.hp>>e.progress>>e.tier>>e.experimental>>e.moving>>e.fixed>>e.wet)||
           e.side<0||e.side>=g.players||k<0||k>=MeshCount||!(trainedUnit(Kind(k))||(k>=HQ&&k<=ShieldHub))||
           !valid(e.p)||!(e.hp>0&&e.hp<=1.e7f&&e.progress>=0&&e.progress<=1&&fabsf(e.face)<1.e6f)||
           e.tier<1||e.tier>3||(e.experimental&&k!=Factory&&k!=Tank&&k!=Arty))return false;
        e.id=last=id;e.k=Kind(k);e.sight=2;e.contacts[viewer]=2;
        e.shore=g.nav.coast(e.p);
        if(e.side==viewer){
            int aboard=0;
            if(!readPrivateUnit(s,e,aboard))return false;
            if(aboard)loads[e.id]=aboard;
        }
        army.push_back(std::move(e));
    }
    int sky,light,spans;
    if(!(s>>sky>>light>>spans)||sky<0||sky>cycling||light<0||light>cycling||
       spans<0||spans>FieldState::spanLimit)return false;
    FieldState terrain;
    terrain.spans.resize(spans);
    for(auto& b:terrain.spans)if(!(s>>b.a.x>>b.a.z>>b.b.x>>b.b.z>>b.hp>>b.until)||
        !valid(b.a)||!valid(b.b)||dist(b.a,b.b)<1||dist(b.a,b.b)>FieldState::spanLength||
        b.hp<0||b.hp>260||b.until<0)return false;
    vector<Effect> fx;
    for(;;){
        char tag;
        if(!(s>>tag))return false;
        if(tag=='X')break;
        if(tag=='S'){
            FieldState::Scar scar{};
            if(terrain.scars.size()>=FieldState::scarLimit||!(s>>scar.p.x>>scar.p.z>>scar.radius)||
               !valid(scar.p)||(scar.radius!=2.5f&&scar.radius!=nukeRadius))return false;
            terrain.scars.push_back(scar);
        }else if(tag=='F'){
            FieldState::Flame flame{};
            if(terrain.flames.size()>=FieldState::flameLimit||!(s>>flame.cell>>flame.until)||
               flame.cell<0||flame.cell>=g.nav.N||flame.until<tick||flame.until-tick>FieldState::burnTicks)return false;
            terrain.flames.push_back(flame);
        }else if(tag=='E'){
            Effect f{};f.side=viewer;
            if(fx.size()>=512||!(s>>f.a.x>>f.a.z>>f.b.x>>f.b.z>>f.y1>>f.y2>>f.time>>f.ttl>>f.burst>>f.nuclear)||
               !(fabsf(f.a.x)<4096&&fabsf(f.a.z)<4096&&fabsf(f.b.x)<4096&&fabsf(f.b.z)<4096&&
                 fabsf(f.y1)<4096&&fabsf(f.y2)<4096&&f.ttl>0&&f.ttl<3600&&f.time>=0&&f.time<=f.ttl))return false;
            fx.push_back(f);
        }else return false;
    }
    s>>std::ws;if(!s.eof())return false;
    for(auto& scar:terrain.scars)g.cover[g.nav.cell(scar.p)].cleared=true;
    for(auto& f:terrain.flames)g.cover[f.cell].cleared=true;
    g.career.setClimate(sky,light);g.field=std::move(terrain);g.fx.swap(fx);
    g.all.swap(army);g.beacons.swap(sites);g.ticks=tick;g.time=tick*dt;g.winner=winner;g.result=std::move(result);
    for(int i=0;i<g.players;++i)g.team[i]=std::move(team[i]);
    if(initial)dest=std::move(g);
    room.wire->loads.swap(loads);
    if(!room.live()||!room.duel)room.ready=ready;
    if(serial!=room.wire->serial){
        room.wire->serial=serial;
        room.lastOrder=reply.accepted;room.feedback=std::move(reply.feedback);++room.replies;
    }
    room.received=true;
    return true;
}
