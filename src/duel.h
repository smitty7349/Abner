// A network seat never owns a profile. Preserve local setup across private
// matches, including an interrupted connection during the first snapshot.
struct RoomState {
    bool configuring=false,duel=false,leave=false;
    int page=0;
    bool hill=false,giant=false,compact=false;
    int minutes=10,sky=cycling,light=cycling,map=0;
    float feedbackTime=0,markerTime=0;
    unsigned lastReply=0;
    V marker{};
    bool restore=false;
    MapId localMap{};
    MatchMode localMode{};
    Difficulty localDifficulty{};
    bool localFixed=false,localGiant=false;
    int localLineup=0,localSeed=0;
    std::array<bool,maxSides> localBots{};
    void remember(const Game& g){
        if(restore)return;
        restore=true;
        localMap=g.nav.id;localSeed=g.nav.seed;localGiant=g.nav.colossal;
        localLineup=g.lineup();localDifficulty=g.difficulty;localFixed=g.stationary;localMode=g.mode;
        std::copy_n(g.bots,maxSides,localBots.begin());
    }
    Landscape preview()const{return Landscape(MapId(map),1,giant);}
    MatchMode mode()const{
        return battlefields[map].frontier?MatchMode::Frontier:hill?MatchMode::Hill:MatchMode::Blitz;
    }
    MatchRules rules()const{
        auto r=defaultMatches()[int(mode())];
        r.minutes=minutes;r.metal=giant?1200:700;
        if(mode()==MatchMode::Frontier){r.pace=100;r.outposts=giant?20:10;}
        if(mode()==MatchMode::Blitz)r.points=minutes*50;
        return r;
    }
    static const char* title(MatchMode m){
        return m==MatchMode::Frontier?"Frontier":m==MatchMode::Hill?"King of the hill":"Blitz";
    }
    static const char* goal(MatchMode m){
        if(m==MatchMode::Frontier)return "Score a point per post each second. Owning every post doubles your rate.";
        if(m==MatchMode::Hill)return "Hold C longer. Ties or a stronger enemy inside the ring stop your score.";
        return "Hold more posts to drain rival points. Empty their pool or lead when time runs out.";
    }
};
