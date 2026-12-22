#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "checkpoint.h"
#include "crew.h"
#include "game.h"
#include <cstring>
#include <compressapi.h>
#pragma comment(lib,"cabinet.lib")
#include <filesystem>
#include <fstream>
#include <type_traits>

namespace riven {
namespace {
namespace fs=std::filesystem;

// Native Windows little-endian data. Bump this for changes to the record
// order, enum values, simulation constants or generated map geometry.
constexpr uint32_t legacyFormat=3,format=17;
constexpr size_t maxBytes=32u<<20,maxExtra=4u<<20;
constexpr int maxEntities=32768,maxCounter=100000000;
constexpr char magic[]="ABNERCHK";
struct Invalid {};
void require(bool condition){if(!condition)throw Invalid{};}
bool between(int n,int lo,int hi){return n>=lo&&n<=hi;}

// One field list for both directions. Never persist pointers, object padding,
// container headers or unchecked boolean and enum representations.
template<bool Read>
struct Archive {
    string& bytes;
    size_t at=0;
    uint32_t version=format;
    bool movie=false;
    std::shared_ptr<const Game>* baseline=nullptr;
    template<class T>
    void field(T& v){
        using U=std::remove_cv_t<T>;
        if constexpr(std::is_same_v<U,bool>){
            uint8_t bit=0;
            if constexpr(!Read)bit=v?1:0;
            field(bit);
            require(bit<=1);
            if constexpr(Read)v=bit!=0;
        }else if constexpr(std::is_enum_v<U>){
            int n=0;
            if constexpr(!Read){
                n=int(v);
                if constexpr(std::is_same_v<U,Kind>)if(version<8){
                    require(n<Vanguard||n==MeshCount);
                    if(n==MeshCount)n=Vanguard;
                }
            }
            field(n);
            if constexpr(std::is_same_v<U,Kind>){
                if(version<8){
                    require(n<=Vanguard);
                    if(n==Vanguard)n=MeshCount;
                }
                require(between(n,Raider,MeshCount));
            }
            if constexpr(std::is_same_v<U,Domain>)require(between(n,Land,Reef));
            if constexpr(Read)v=U(n);
        }else if constexpr(std::is_arithmetic_v<U>){
            if constexpr(Read){
                require(sizeof(U)<=bytes.size()-at);
                std::memcpy(&v,bytes.data()+at,sizeof(U));
                at+=sizeof(U);
            }else{
                require(bytes.size()+sizeof(U)<=maxBytes);
                bytes.append(reinterpret_cast<const char*>(&v),sizeof(U));
            }
            if constexpr(std::is_floating_point_v<U>)require(std::isfinite(v)&&std::abs(v)<1.e9);
            if constexpr(std::is_same_v<U,int>)require(between(v,-maxCounter,maxCounter));
        }else if constexpr(std::is_same_v<U,V>){
            field(v.x);field(v.z);
            require(fabsf(v.x)<65536&&fabsf(v.z)<65536);
        }else{
            if constexpr(std::is_same_v<U,std::array<int,MeshCount>>){
                for(int i=0;i<(version<8?Vanguard:MeshCount);++i)field(v[i]);
            }else for(auto& item:v)field(item);
        }
    }
    template<class... T>void operator()(T&... values){(field(values),...);}
    template<class C>uint32_t count(const C& data,size_t maximum){
        if constexpr(!Read)require(data.size()<=maximum);
        uint32_t n=uint32_t(data.size());
        field(n);
        require(n<=maximum);
        return n;
    }
    template<class C,class Visit>void list(C& data,size_t maximum,Visit each){
        auto n=count(data,maximum);
        if constexpr(Read)data.resize(n);
        for(auto& item:data)each(item);
    }
    template<class S>void blob(S& data,size_t maximum){
        auto n=count(data,maximum);
        if constexpr(Read){
            require(n<=bytes.size()-at);
            data.assign(bytes.data()+at,n);at+=n;
        }else{
            require(bytes.size()+n<=maxBytes);
            bytes.append(data);
        }
    }
};

bool building(Kind k){return k>=Mine&&k<=ShieldHub;}
bool canTrain(Kind line,Kind k){
    if(producer(line))for(int i=0;i<slotsFor(line);++i)if(product(line,i)==k)return true;
    return false;
}

template<class IO,class G>
void recordOpening(IO& io,G& g){
    auto& o=g.opener;
    auto& h=o.habits;
    auto& l=g.lesson;
    auto plan=[&](auto& k){io(k);require(k==Engineer||building(k));};
    auto unit=[&](auto& k){io(k);require(k!=Engineer&&trainedUnit(k));};
    auto tier=[&](auto& t){
        io(t.kind,t.tier);
        require((t.kind==HQ||building(t.kind))&&between(t.tier,2,3));
    };
    // A composed plan can include extra producers, upgrades and the user's
    // initial economy, even when each individual example has hit its limit.
    io.list(o.plan,5*maxOpening,plan);
    io.list(o.base,maxLayout,[&](auto& site){io(site.k,site.p);require(building(site.k));});
    io.list(h.additions,maxOpening,plan);
    io.list(h.production,maxOpening,unit);
    io.list(h.upgrades,maxOpening,tier);
    io(h.ore,h.stance,h.rally);
    require(between(h.ore,0,2)&&between(h.stance,-1,2)&&between(h.rally,0,2));
    io(o.layoutAt,o.trained,o.upgraded,o.stopped,o.wantLayout,o.active,o.complete,o.used,o.done,o.home);
    require(between(o.layoutAt,0,int(o.plan.size()))&&between(o.done,0,int(o.plan.size())));
    require(between(o.trained,0,int(h.production.size()))&&between(o.upgraded,0,int(h.upgrades.size())));
    io.blob(o.status,1024);
    io(g.openingLayoutSent);
    io.list(g.observed,maxOpening,[&](auto& e){
        io(e.id);plan(e.kind);io(e.count,e.wet);
        require(between(e.id,1,g.serial)&&between(e.count,1,maxEntities));
    });
    io(l.next,l.stance,l.rally);
    require(l.next>=0&&between(l.stance,-1,2)&&between(l.rally,0,2));
    io.list(l.training,maxOpening,[&](auto& e){io(e.first);unit(e.second);require(between(e.first,1,l.next));});
    io.list(l.tiers,maxOpening,tier);
}

template<class IO,class G>
void recordCareer(IO& io,G& g){
    auto& v=g.voyage;
    io(g.relay,v.index,v.caches,v.value,v.lastOwner,v.lastValue,v.achieved);
    require(between(g.relay,-1,g.rules.outposts-1)&&between(v.index,-1,int(operations.size())-1));
    require(between(v.lastOwner,-1,g.players-1)&&v.caches>=0&&v.value>=0&&v.lastValue>=0);
    if(v.active()){
        const auto& op=v.mission();
        require(g.nav.id==op.map&&g.mode==op.mode&&g.players==op.sides);
    }
    auto& c=g.career;
    io(c.enabled,c.weather,c.province,c.rival,c.paint,c.skin,c.elite,c.rank,c.skills,
       c.captured,c.islands,c.built,c.mines,c.trained,c.naval,c.losses,c.defeated,
       c.deficit,c.peak,c.recalls,c.income,c.made);
    require(between(c.province,-1,mapCount-1)&&between(c.rival,0,3)&&between(c.rank,1,50));
    require(io.version>=12||(v.index<10&&c.elite<10));
    require(between(c.elite,-1,operationCount-1)&&between(c.paint,0,io.version>=12?paintCount-1:5)&&between(c.skin,0,3));
    for(int n:c.skills)require(between(n,0,careerSkillLimit));
    for(int n:c.made)require(n>=0);
    for(int n:{c.captured,c.islands,c.built,c.mines,c.trained,c.naval,c.losses,c.defeated,
               c.deficit,c.peak,c.recalls})require(n>=0);
    require(c.income>=0);
}

template<class IO,class G>
void recordEntities(IO& io,G& g){
    auto id=[&](int i){return between(i,0,g.serial);};
    auto beacon=[&](int i){return between(i,-1,g.rules.outposts-1);};
    auto order=[&](auto& o){
        io(o.p,o.focus,o.patrol,o.beacon,o.construction,o.planned,o.landing,o.pickup,o.autoBuild,
           o.repair,o.fromProfile,o.secure);
        if(io.version>=8){
            io(o.recover,o.workTicks);
            require(between(o.recover,-80,g.serial)&&between(o.workTicks,0,Recovery::restoreTicks));
        }
        require(id(o.focus)&&beacon(o.beacon)&&between(o.secure,-1,crewWait-1));
        if(o.secure>=0)require(o.beacon>=0&&!o.focus&&!o.patrol&&!o.construction&&!o.landing&&
                               !o.pickup&&!o.repair&&o.planned==MeshCount);
        require(o.planned==MeshCount||(o.construction&&building(o.planned)));
    };
    // Targets, production origins and rally points can outlive their source.
    // Preserve those IDs and let the normal simulation expire them.
    int last=0;
    io.list(g.all,maxEntities,[&](auto& e){
        io(e.id,e.side,e.k,e.p,e.face,e.hp,e.cd,e.progress,e.built,e.hit,e.reboot,
           e.landCd,e.waterCd,e.airCd,e.carrier,e.fetch,e.builder,e.shore,e.shield,e.shieldDelay,
           e.repairFlash,e.absorbed,e.repeat,e.moving,e.returning,e.wet,e.fixed,e.sight);
        for(int s=0;s<(io.version>=11?maxSides:4);++s)io(e.contacts[s]);
        io(e.pickup,e.drop,e.loading,e.hasDrop,e.dropBeacon,e.share,e.assist,e.job,e.ticket,
           e.stance,e.finishedTick,e.wave,e.partner,e.escort,e.tier,e.upgradePending,e.merit,e.cohesion);
        if(io.version>=11){
            io(e.wing,e.experimental);
            require(!e.experimental||(e.tier==3&&(e.k==Factory||e.k==Tank||e.k==Arty)));
            require(between(e.wing,0,g.teamSize()-1));
        }
        if(io.version>=8){
            io(e.abilityUntil,e.abilityReady,e.disabledUntil,e.drones,e.idleSince,e.nextDrone,
               e.serviceReady,e.formation,e.experienceTicks,e.callSign,e.guardUntil,e.inflicted,
               e.deployed,e.rebuilt,e.inspired);
            require(between(e.drones,0,e.droneLimit())&&between(e.formation,0,ConstructionCorps));
            require(e.experienceTicks>=0&&e.callSign>=0&&e.inflicted>=0&&(!e.deployed||e.k==Fortress));
            for(int n:{e.abilityUntil,e.abilityReady,e.disabledUntil,e.idleSince,e.nextDrone,e.serviceReady,e.guardUntil})require(n>=0);
        }
        require(e.id>last&&id(e.id)&&between(e.side,0,g.players-1));last=e.id;
        require(trainedUnit(e.k)||e.k==HQ||building(e.k));
        require(!e.fixed||e.k==HQ);
        require(e.progress>=0&&e.progress<=1&&e.shield>=0&&between(e.merit,0,io.version>=8?18:9));
        require(id(e.carrier)&&id(e.fetch)&&id(e.builder)&&id(e.partner)&&beacon(e.dropBeacon));
        require(between(e.sight,0,2)&&between(e.tier,1,3)&&between(e.ticket,0,g.nextTicket));
        if(trainedUnit(e.k)){
            require(!e.upgradePending||e.tier<3);
            require(e.hp<=e.type().hp&&e.shield<=e.shieldLimit());
        }
        for(int n:e.contacts)require(between(n,0,2));
        require(e.job>=Job::Idle&&e.job<=Job::Tech&&e.stance>=Stance::Balanced&&e.stance<=Stance::Attack);
        require(between(e.wave,0,g.nextWave));
        io.list(e.queue,30,[&](auto& t){
            io(t.kind,t.origin,t.fromProfile,t.example);
            if(io.version>=11){
                io(t.experimental);
                require(t.experimental==e.experimental&&(!t.experimental||t.kind==Tank||t.kind==Arty));
            }
            require(canTrain(e.k,t.kind)&&id(t.origin)&&between(t.example,0,g.lesson.next));
        });
        require(!e.queue.empty()||e.job==Job::Idle);
        io.list(e.orders,maxBuilderOrders,[&](auto& o){
            order(o);
            require(o.secure<0||(!e.side&&e.k==Engineer));
        });
        io.list(e.rally,16,[&](auto& o){order(o);require(o.secure<0&&o.pulse==-1);});
    });
    io.list(g.waves,maxEntities,[&](auto& w){
        io(w.id,w.total,w.ready,w.stage);order(w.order);
        require(w.order.secure<0&&w.order.pulse==-1);
        require(between(w.id,1,g.nextWave)&&between(w.ready,0,w.total));
        io.list(w.slots,maxEntities,[&](auto& s){
            io(s.producer,s.index,s.member);
            require(id(s.producer)&&between(s.index,0,29)&&id(s.member));
        });
        require(w.total==int(w.slots.size()));
    });
}

template<class IO,class G>
void recordBattle(IO& io,G& g){
    for(int i=0;i<(io.version>=11?maxSides:4);++i){
        auto& s=g.team[i];
        io(s.metal,s.income,s.think,s.points,s.cap,s.load,s.reserved,s.units,s.held,s.turn,
           s.trees,s.rocks,s.completedUpgrades,s.captures,s.hillTicks,s.outpostTicks,s.bonusTicks,
           s.core,s.coreTier,s.hqTier,s.powerWait);
        if(io.version>=11)io(s.advancedPower);
        io(s.crystals,s.biomass,s.crystalTicks,s.biomassTicks,s.boostTicks,s.boosting);
        require(between(s.crystals,0,resourceCap)&&between(s.biomass,0,resourceCap));
        require(between(s.crystalTicks,0,120*ticksPerSecond-1)&&between(s.biomassTicks,0,60*ticksPerSecond-1));
        require(between(s.boostTicks,0,boostDuration));
        require(between(s.held,0,g.rules.outposts)&&between(s.coreTier,0,3)&&between(s.hqTier,0,3));
        require(s.cap>=0&&s.load>=0&&s.reserved>=0&&s.turn>=0&&s.units>=0);
        require(s.trees>=0&&s.rocks>=0&&s.captures>=0&&s.hillTicks>=0&&s.outpostTicks>=0&&s.bonusTicks>=0);
        require(int(s.byOutpost.size())==g.rules.outposts);
        for(auto& ticks:s.byOutpost){io(ticks);require(between(ticks,0,g.ticks));}
        auto& n=s.nuke;
        io(n.stage,n.core,n.remaining,n.paused,n.target);
        require(n.stage>=NukeStage::Idle&&n.stage<=NukeStage::Incoming&&between(n.core,0,g.serial));
        for(auto& p:s.satellites){io(p.p,p.until,p.ready);require(p.until>=0&&p.ready>=0);}
    }
    require(int(g.beacons.size())==g.rules.outposts);
    for(auto& b:g.beacons){
        io(b.p,b.owner,b.contested,b.claim);
        for(int i=0;i<(io.version>=11?maxSides:4);++i)io(b.weight[i]);
        io(b.claimant);
        require(between(b.owner,-1,g.players-1)&&between(b.claimant,-1,g.players-1)&&fabsf(b.claim)<=1);
        for(int w:b.weight)require(w>=0);
    }
    for(auto& f:g.flags){
        io(f.home,f.p,f.carrier,f.returnTick,f.dropped);
        require(between(f.carrier,0,g.serial)&&f.returnTick>=0);
    }
    io(g.frontierLeader,g.leadTick,g.clinchedTick);
    require((g.frontierLeader==g.drawCode()||between(g.frontierLeader,-1,g.players-1))&&
            between(g.leadTick,-1,g.ticks)&&between(g.clinchedTick,-1,g.ticks));
    io.list(g.frontierHistory,1441,[&](auto& scores){for(int i=0;i<(io.version>=11?maxSides:4);++i)io(scores[i]);});
    io.list(g.fx,maxEntities*4,[&](auto& e){
        io(e.a,e.b,e.y1,e.y2,e.time,e.ttl,e.side,e.burst,e.nuclear);
        require(between(e.side,0,g.players-1)&&e.time>=0&&e.time<=e.ttl&&e.ttl>0);
    });
    if(io.version>=11)io.list(g.barrages,maxEntities,[&](auto& b){
        io(b.p,b.source,b.side,b.until);
        require(between(b.side,0,g.players-1)&&between(b.source,1,g.serial)&&
            b.until>=g.ticks&&b.until-g.ticks<=barrageDelay&&b.p.x>=0&&b.p.z>=0&&b.p.x<=g.nav.W&&b.p.z<=g.nav.H);
    });
    io.list(g.fallout,1024,[&](auto& f){io(f.p,f.until);require(f.until>=0);});
}

template<bool Read,class G,class S>
void record(Archive<Read>& io,G& g,S& extra){
    int map=int(g.nav.id),seed=g.nav.seed;
    auto rules=g.rules;
    auto mode=g.mode;
    io(map,seed,mode,g.players,g.difficulty,g.stationary);
    for(int i=0;i<(io.version>=11?maxSides:4);++i)io(g.bots[i]);
    bool colossal=g.nav.colossal;
    if(io.version>=11){
        io(colossal,g.teams,g.allyAuto,g.eight);
        require((!colossal&&!g.teams)||mode==MatchMode::Frontier);
        if(g.eight)require(colossal&&(g.teams?(g.players==2||g.players==4):g.players==8));
        else require(!g.teams||g.players==2);
    }
    io(rules.minutes,rules.points,rules.recovery,rules.metal,rules.pace,rules.outposts);
    require(between(map,0,mapCount-1)&&between(seed,0,999999));
    require(between(g.players,2,g.eight?8:4)&&!g.bots[0]&&g.difficulty>=Difficulty::Easy&&g.difficulty<=Difficulty::Hard);
    require(mode>=MatchMode::Classic&&mode<=MatchMode::Frontier&&validRules(mode,rules));
    require(battlefields[map].frontier==(mode==MatchMode::Frontier)&&(g.players==2||battlefields[map].frontier));

    // Regenerate the deterministic landscape, scenery, ports and seams with
    // the original HQs first. Erase the new entities only after terrain setup.
    if constexpr(Read){
        if(io.baseline&&*io.baseline){
            // A film cannot switch map, rules or seats. Start from a pristine
            // copy of the generated map, never from a previous damaged field.
            const Game& base=**io.baseline;
            require(map==int(base.nav.id)&&seed==base.nav.seed&&colossal==base.nav.colossal&&
                    mode==base.mode&&base.players==g.players&&g.eight==base.eight&&g.teams==base.teams&&
                    rules.outposts==base.rules.outposts&&rules.metal==base.rules.metal&&
                    rules.pace==base.rules.pace&&rules.points==base.rules.points&&
                    rules.minutes==base.rules.minutes&&rules.recovery==base.rules.recovery);
        }else{
            g.nav.load(MapId(map),seed,colossal);
            bool active=g.allyAuto;
            g.reset(mode,rules);g.allyAuto=active;
            g.all.clear();
            if(io.baseline)*io.baseline=std::make_shared<Game>(g);
        }
    }
    io(g.serial,g.ticks,g.nextTicket,g.nextWave,g.dispatched,g.sent,g.sharedOrders,g.blockedSites);
    require(g.serial>=g.players&&g.ticks>=0&&g.nextTicket>=0&&g.nextWave>=0);
    require(!rules.minutes||g.ticks<rules.minutes*60*ticksPerSecond||(io.movie&&g.ticks==rules.minutes*60*ticksPerSecond));
    if constexpr(Read)g.time=g.ticks*dt;
    recordCareer(io,g);
    recordOpening(io,g);
    recordEntities(io,g);
    recordBattle(io,g);
    require(int(g.cover.size())==g.nav.N);
    if(io.movie){
        // Four cells per byte. Colossal terrain can cover 1.3 million cells.
        for(int i=0;i<g.nav.N;i+=4){
            unsigned char bits=0;
            if constexpr(!Read)for(int j=0;j<4&&i+j<g.nav.N;++j){
                auto& t=g.cover[i+j];bits|=static_cast<unsigned char>((int(t.spent)+2*int(t.cleared))<<(2*j));
            }
            io(bits);
            if constexpr(Read)for(int j=0;j<4&&i+j<g.nav.N;++j){
                auto& t=g.cover[i+j];t.spent=(bits>>(2*j))&1;t.cleared=(bits>>(2*j+1))&1;
            }
        }
    }else for(auto& tile:g.cover)io(tile.spent,tile.cleared);
    io.list(g.unseenClearings,g.nav.N,[&](auto& i){io(i);require(between(i,0,g.nav.N-1));});
    io.list(g.pickups,g.nav.N,[&](auto& p){
        io(p.p,p.amount,p.until,p.crystals,p.biomass);
        require(p.amount>=0&&between(p.crystals,0,p.amount)&&between(p.biomass,0,p.amount));
    });
    io.blob(extra,maxExtra);

    // Cache order affects how units share long routes. Save just the keys,
    // rebuilding the potentially large flow fields in insertion order.
    auto count=io.count(g.nav.cache,72);
    for(uint32_t i=0;i<count;++i){
        int goal=0;
        Domain domain=Land;
        if constexpr(!Read){goal=g.nav.cache[i].goal;domain=g.nav.cache[i].domain;}
        io(goal,domain);
        require(between(goal,0,g.nav.N-1)&&domain!=Air&&domain!=Hover);
        if constexpr(Read)g.nav.cacheFlow(goal,domain);
    }
}

// Keep the v3 body intact. Its count-checked entity and order lists also
// determine the exact order of the v4 additions, with no second set of IDs.
template<bool Read,class G>
void recordDeployment(Archive<Read>& io,G& g){
    auto validPoint=[&](V p){
        return p.x>=2&&p.z>=2&&p.x<=g.nav.W-2&&p.z<=g.nav.H-2;
    };
    for(auto& e:g.all){
        io(e.tideReady);
        require(e.tideReady==0||((e.k==Sub||(io.version>=12&&e.k==Engineer))&&e.tideReady>0));
        for(auto& t:e.queue){
            io(t.loaded);
            if(!t.loaded){require(t.cargo.empty());continue;}
            require(loadsTransport(e.k,t.kind));
            if(io.version>=9){
                io.list(t.cargo,transportSeats(t.kind),[&](auto& k){io(k);});
                require(validCargo(t.kind,t.cargo));
            }else{
                // The old loaded bit always meant a two-tank, two-flak drop.
                require(t.kind==Ferry);
                if constexpr(Read)t.cargo=defaultCargo(Ferry);
                else require(t.cargo==defaultCargo(Ferry));
            }
        }
        for(auto& o:e.orders){
            io(o.pulse);
            if(o.pulse==-1)continue;
            require(o.pulse>=0&&o.pulse<=pulseSeconds&&e.k==Engineer&&validPoint(o.p));
            require(o.construction&&o.planned==MeshCount&&!o.focus&&o.beacon==-1&&
                    !o.patrol&&!o.landing&&!o.pickup&&!o.repair&&!o.autoBuild&&!o.fromProfile);
        }
    }
    io.list(g.pulses,pulseLimit*g.players,[&](auto& tile){
        io(tile.p,tile.side,tile.water);
        require(between(tile.side,0,g.players-1)&&validPoint(tile.p));
        require(tile.water==g.waterTile(tile.p));
    });
    for(int side=0;side<g.players;++side)require(g.pulseCount(side)<=pulseLimit);
    auto& orbit=g.orbit;
    io(orbit.link,orbit.progress,orbit.owner);
    for(int i=0;i<(io.version>=11?maxSides:4);++i)io(orbit.won[i]);
    io(orbit.science);
    require(between(orbit.link,-1,g.players-1)&&between(orbit.owner,-1,g.players-1));
    require(between(orbit.progress,0,Orbit::goal));
    for(int wins:orbit.won)require(wins>=0);
    io(g.completeRecords);
    for(int side=0;side<(io.version>=11?maxSides:4);++side){
        auto& army=g.armies[side];
        io(army.trained,army.lost,army.defeats,army.captures,army.landings);
        for(auto counts:{&army.trained,&army.lost,&army.defeats,&army.captures})
            for(int n:*counts)require(n>=0);
        require(army.landings>=0);
    }
}

template<class IO,class G>
void recordCommand(IO& io,G& g){
    uint32_t marker=0x35444d43; // CMD5
    io(marker);require(marker==0x35444d43);
    io(g.career.faction,g.career.path,g.career.planet);
    require(between(g.career.faction,0,5)&&between(g.career.path,0,2)&&between(g.career.planet,0,2));
    require(g.space.archive(io,g.players,int(g.beacons.size())));
    auto& r=g.officer;
    io(r.formation,r.economy,r.repairs,r.wanted);
    require(between(r.formation,0,4));
    for(auto& row:r.wanted)for(int n:row)require(between(n,0,maxEntities));
    io.list(r.arrivals,maxEntities,[&](auto& pair){
        io(pair.first,pair.second);require(between(pair.first,1,9)&&between(pair.second,1,g.serial));
    });
    for(int side=0;side<(io.version>=11?maxSides:4);++side){
        auto& stock=g.stocks[side];
        io(stock.pulse,stock.stasis);
        require(between(stock.pulse,0,pulseLimit)&&between(stock.stasis,0,pulseLimit));
    }
    for(auto& tile:g.pulses)io(tile.stasis);
    for(auto& e:g.all){
        io(e.slowedUntil,e.fabricating);
        require(e.slowedUntil>=0&&e.fabricating>=0&&e.fabricating<8);
        io.list(e.fabrication,8,[&](auto& n){io(n);require(e.k==Factory&&between(n,0,1));});
        require(!e.fabrication.empty()||e.fabricating==0);
        for(auto& t:e.queue){io(t.squad);require(between(t.squad,0,9)&&(!t.squad||!e.side));}
        for(auto& o:e.orders){io(o.stasis);require(!o.stasis||o.pulse>=0);}
    }
}

// Version 5 readers ignore mobile tiers and could never pay a deferred unit
// upgrade. Keep the older layout only when its rules can reproduce the match.
bool expandedSettings(const Game& g){
    auto& c=g.career;
    return c.fixedSky||c.lightMode||c.elite>=6||g.voyage.index>=6||
           std::any_of(c.skills.begin(),c.skills.end(),[](int n){return n>3;})||
           std::any_of(g.all.begin(),g.all.end(),[](const Entity& e){
               return trainedUnit(e.k)&&(e.tier>1||e.upgradePending);
           });
}
template<class IO,class G>
void recordClimate(IO& io,G& g){
    auto& c=g.career;
    io(c.fixedSky,c.lightMode);
    require(between(c.fixedSky,0,cycling-1)&&between(c.lightMode,0,cycling)&&!(c.weather&&c.fixedSky));
}

// Version 7 adds live solo drops. Earlier saves continue the game they
// started, without granting a fresh round of rewards halfway through.
template<bool Read,class G>
void recordPods(Archive<Read>& io,G& g){
    auto& drops=g.space.drops;
    if(io.version>=8)io(drops.enabled);
    else if constexpr(Read)drops.enabled=true;
    io.list(drops.pods,g.players*2,[&](auto& pod){
        io(pod.p,pod.cargo,pod.claimed,pod.contested);
        require(g.ticks>=SupplyDrops::first&&!(pod.claimed&&pod.contested));
        require(pod.p.x>=1&&pod.p.z>=1&&pod.p.x<g.nav.W-1&&pod.p.z<g.nav.H-1);
        require(pod.cargo==MeshCount||pod.cargo==Tank||pod.cargo==Boat||
                pod.cargo==Truck||pod.cargo==Raider);
        require(g.nav.ok(g.nav.cell(pod.p),pod.cargo==Boat?Sea:Land));
    });
}

// Append the economy to the v9 layout. The original fallout list supplies
// both the count and ordering, including zones with an unknown owner.
template<class IO,class G>
void recordCombat(IO& io,G& g){
    for(int side=0;side<(io.version>=11?maxSides:4);++side){
        auto& army=g.armies[side];
        auto& c=army.combat;
        io(c.kills,c.destroyedValue,c.bounty,c.salvage,c.xp,c.flagships,c.veterans,c.upgraded,c.partial);
        require(c.valid());
    }
    for(auto& zone:g.fallout){
        io(zone.side);
        require(between(zone.side,-1,g.players-1));
    }
}

bool adaptiveMatch(const Game& game){
    const auto& style=game.botStyle;
    constexpr std::array<int,MeshCount> empty{};
    if(game.playerTraining!=empty||style.personalized()||style.samples||style.preference!=empty||style.stance!=-1)return true;
    for(const auto& m:game.recon)if(m.count!=empty||m.seenAt!=empty||m.water!=empty)return true;
    return false;
}

// Freeze the opening and production mix at deployment. Each side remembers
// only aggregate sightings. An older checkpoint starts with neither.
template<class IO,class G>
void recordAdaptation(IO& io,G& g){
    auto& style=g.botStyle;
    io.list(style.opening,24,[&](auto& k){io(k);require(k==Engineer||building(k));});
    io(style.samples,style.stance,style.rally,style.preference,g.playerTraining);
    for(int i=0;i<MeshCount;++i)if(g.playerTraining[i]){
        require(g.teams&&trainedUnit(Kind(i))&&between(g.playerTraining[i],1,g.armies[0].trained[i]));
    }
    require(between(style.samples,0,10)&&between(style.stance,-1,2)&&between(style.rally,0,2));
    for(int n:style.preference)require(between(n,0,100));
    for(int side=0;side<maxSides;++side){
        auto& m=g.recon[side];
        io(m.count,m.seenAt,m.water);
        for(int k=0;k<MeshCount;++k){
            require(between(m.count[k],0,maxEntities)&&between(m.seenAt[k],0,g.ticks));
            require(between(m.water[k],0,m.count[k]));
            require(side<g.players||(!m.count[k]&&!m.seenAt[k]));
        }
    }
    io.list(style.upgrades,2*(ShieldHub-HQ+1),[&](auto& goal){
        io(goal.kind,goal.tier);
        require(goal.kind>=HQ&&goal.kind<=ShieldHub&&between(goal.tier,2,3));
    });
    if(io.version>=14)for(auto& row:style.lessons){
        io(row);
        for(int i=0;i<MeshCount;++i)if(row[i])require(trainedUnit(Kind(i))&&between(row[i],1,100));
    }
}

bool hasRareState(const Side& s){
    return s.rareEarths||s.rareTicks||s.research!=std::array<bool,rareSpecs.size()>{};
}

// Format 15 appends match-only balances. The regenerated map and restored
// buildings determine which extractors are working, even for older saves.
template<class IO,class G>
void recordRare(IO& io,G& g){
    for(int i=0;i<maxSides;++i){
        auto& s=g.team[i];
        io(s.rareEarths,s.rareTicks,s.research);
        require(between(s.rareEarths,0,rareCap)&&between(s.rareTicks,0,rareInterval-1));
        require(s.rareEarths<rareCap||!s.rareTicks);
        require(i<g.players||!hasRareState(s));
    }
    for(auto& p:g.pickups){io(p.rareEarths);require(between(p.rareEarths,0,2));}
}

// Format 16 keeps the orders left behind by a lost engineer. A paid
// foundation retains its original entity and progress. Only an unpaid
// footprint can turn into a new site and incur a construction charge.
template<bool Read,class G>
void recordBuildRecovery(Archive<Read>& io,G& g){
    io.list(g.buildReserve,maxBuildReserve,[&](auto& o){
        io(o.p,o.planned,o.focus,o.fromProfile);
        if constexpr(Read)o.construction=o.autoBuild=true;
        require(o.construction&&o.autoBuild&&o.p.x>=0&&o.p.x<=g.nav.W&&o.p.z>=0&&o.p.z<=g.nav.H);
        if(!o.focus){
            require(building(o.planned));
            V size=footprint(o.planned);
            require(o.p.x>=size.x&&o.p.x<=g.nav.W-size.x&&o.p.z>=size.z&&o.p.z<=g.nav.H-size.z);
            if(o.planned==Mine)
                require(std::any_of(g.seams.begin(),g.seams.end(),[&](V p){return sq(p-o.p)==0;}));
            else require(sq(snapSite(o.planned,o.p)-o.p)==0);
            return;
        }
        require(o.planned==MeshCount&&between(o.focus,1,g.serial));
        auto site=std::lower_bound(g.all.begin(),g.all.end(),o.focus,[](const Entity& e,int id){return e.id<id;});
        bool exists=site!=g.all.end()&&site->id==o.focus;
        if(exists)require(!site->side&&building(site->k));
        // The site can be destroyed or completed between worker loss and
        // the next assignment tick. Never recreate it from a stale order.
        if constexpr(Read)if(!exists||site->hp<=0||site->progress>=1)o.construction=false;
    });
    if constexpr(Read)g.buildReserve.erase(std::remove_if(g.buildReserve.begin(),g.buildReserve.end(),
        [](const Order& o){return !o.construction;}),g.buildReserve.end());

    bool queued=false;
    for(auto& e:g.all)for(auto& t:e.queue){
        io(t.replacement);
        if(!t.replacement)continue;
        require(!queued&&!e.side&&!e.wing&&e.k==HQ&&t.kind==Engineer&&t.origin==e.id&&
                !t.loaded&&!t.experimental&&!t.squad&&!t.example&&!t.fromProfile);
        queued=true;
    }
}

// The checksum detects accidental corruption. Validate the payload on its
// own merits before handing anything to the live simulation.
uint64_t checksum(const string& bytes){
    uint64_t h=14695981039346656037ULL;
    for(unsigned char c:bytes){h^=c;h*=1099511628211ULL;}
    return h;
}

#include "battalion_save.h"
#include "living_save.h"
#include "diplomacy_save.h"
template<class IO,class G>void recordStrategy(IO& io,G& g){
    recordBattalions(io,g);
    recordLiving(io,g);
    recordDiplomacy(io,g);
}

fs::path fileFor(int slot,int bank){
    require(between(bank,0,saveBanks-1));
    require(between(slot,0,2));
    std::wstring folder(32768,L'\0');
    auto length=GetEnvironmentVariableW(L"LOCALAPPDATA",folder.data(),DWORD(folder.size()));
    require(length&&length<folder.size());
    folder.resize(length);
    fs::path root(folder);
    require(root.is_absolute());
    return root/L"Abner"/(L"checkpoint-"+std::to_wstring(slot+1)+(bank?L"-"+std::to_wstring(bank):L"")+L".bin");
}

bool replaceFile(const fs::path& path,const string& bytes){
    fs::create_directories(path.parent_path());
    auto temp=path;
    temp+=L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64())+L".tmp";
    HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;
    bool ok=WriteFile(file,bytes.data(),DWORD(bytes.size()),&written,nullptr)&&
            written==bytes.size()&&FlushFileBuffers(file);
    if(!CloseHandle(file))ok=false;
    if(ok&&MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(temp.c_str());
    return false;
}

struct Snapshot {
    string bytes;
    uint64_t sum=0;
    size_t start=0;
    uint32_t version=0;
};

Snapshot readFile(const fs::path& path,int slot){
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    std::streamoff size=file.tellg();
    require(size>0&&size<=std::streamoff(maxBytes+sizeof(uint64_t)));
    Snapshot snap;
    snap.bytes.resize(size_t(size));
    file.seekg(0);
    require(bool(file.read(snap.bytes.data(),size)));
    require(snap.bytes.compare(0,sizeof(magic)-1,magic)==0);
    Archive<true> io{snap.bytes,sizeof(magic)-1};
    int profile=-1;
    io(snap.version,profile);
    require(snap.version>=legacyFormat&&snap.version<=format&&profile==slot&&snap.bytes.size()>=io.at+sizeof(snap.sum));
    snap.start=io.at;
    io.at=snap.bytes.size()-sizeof(snap.sum);
    io(snap.sum);
    snap.bytes.resize(snap.bytes.size()-sizeof(snap.sum));
    require(snap.sum==checksum(snap.bytes));
    return snap;
}

void writeBody(Archive<false>& out,const Game& game,const string& extra,uint32_t version){
        record(out,game,extra);
        recordDeployment(out,game);
        recordCommand(out,game);
        if(version>=6)recordClimate(out,game);
        if(version>=7)recordPods(out,game);
        if(version>=8)require(game.recovery.archive(out,game));
        if(version>=10)recordCombat(out,game);
        if(version>=12){require(recordDirectives(out,game));require(recordConvoy(out,game));}
        if(version>=13)recordAdaptation(out,game);
        if(version>=15)recordRare(out,game);
        if(version>=16)recordBuildRecovery(out,game);
        if(version>=17)recordStrategy(out,game);
}

void readBody(Archive<true>& in,Game& restored,string& session,const Snapshot& snap){
        record(in,restored,session);
        if(snap.version>=4)recordDeployment(in,restored);
        else restored.completeRecords=false; // Pre-upgrade activity cannot be reconstructed.
        if(snap.version>=5)recordCommand(in,restored);
        if(snap.version>=6)recordClimate(in,restored);
        else require(!expandedSettings(restored));
        if(snap.version>=7)recordPods(in,restored);
        if(snap.version>=8)require(restored.recovery.archive(in,restored));
        if(snap.version>=10)recordCombat(in,restored);
        else if(restored.ticks>0||!restored.completeRecords){
            // Start counting from resume. Never replay kills for old defeats.
            for(auto& army:restored.armies)army.combat.partial=true;
        }
        if(snap.version>=12){require(recordDirectives(in,restored));require(recordConvoy(in,restored));}
        if(snap.version>=13)recordAdaptation(in,restored);
        if(snap.version>=15)recordRare(in,restored);
        if(snap.version>=16)recordBuildRecovery(in,restored);
        if(snap.version>=17)recordStrategy(in,restored);
        require(in.at==snap.bytes.size());
        // All waiting foundations could have expired during the saved tick.
        if(snap.version>=16&&restored.buildReserve.empty())restored.stopBuildRecovery();
        // A full economy() would also schedule and pay for queued orders.
        for(const auto& e:restored.all)if(restored.rareExtractor(e))++restored.team[e.side].rareMines;
}

// Don't remove a newer match if another process replaced the profile's save
// while this game was running.
struct Stamp {bool known=false;uint64_t sum=0;};
std::array<std::array<Stamp,saveBanks>,3> lastSeen{};
}

bool saveCheckpoint(const Game& game,int slot,const string& extra,int bank){
    try{
        const auto path=fileFor(slot,bank);
        require(!game.practice&&game.winner<0&&extra.size()<=maxExtra);
        string bytes=magic;
        Archive<false> out{bytes};
        // Untouched starts retain their original layout. After play begins
        // the unit clocks, additional counters and salvage must travel together.
        const auto& production=game.opener.habits.production;
        bool expanded=!game.recovery.wrecks.empty()||
            std::any_of(production.begin(),production.end(),[](Kind k){return k>=Vanguard;})||
            std::any_of(game.lesson.training.begin(),game.lesson.training.end(),[](auto& t){return t.second>=Vanguard;})||
            std::any_of(game.armies.begin(),game.armies.end(),[](auto& a){return a.includesSpecialists();})||
            std::any_of(game.officer.wanted.begin(),game.officer.wanted.end(),[](auto& row){
                return std::any_of(row.begin()+Vanguard,row.end(),[](int n){return n!=0;});
            })||
            std::any_of(game.all.begin(),game.all.end(),[](auto& e){
                return e.k>=Vanguard||e.callSign||e.merit>9||e.formation||e.inspired||e.disabledUntil||
                    e.experienceTicks||e.serviceReady||e.abilityUntil||e.abilityReady||e.rebuilt||e.inflicted||e.guardUntil||
                    std::any_of(e.queue.begin(),e.queue.end(),[](auto& t){return t.kind>=Vanguard;})||
                    std::any_of(e.orders.begin(),e.orders.end(),[](auto& o){return o.recover!=0;});
            });
        // A completed transport's passengers already carry its entity ID.
        // Only a pending custom order needs an explicit manifest.
        bool manifests=std::any_of(game.all.begin(),game.all.end(),[](auto& e){
            return std::any_of(e.queue.begin(),e.queue.end(),[](auto& t){
                return t.loaded&&(t.kind!=Ferry||t.cargo!=defaultCargo(Ferry));
            });
        });
        bool combat=game.ticks>0||!game.fallout.empty()||
            std::any_of(game.armies.begin(),game.armies.end(),[](auto& a){
                const auto& c=a.combat;
                return c.partial||c.kills||c.destroyedValue||c.bounty||c.salvage||c.xp||c.flagships||c.veterans||c.upgraded;
            });
        const bool large=game.nav.colossal||game.teams||!game.barrages.empty()||
            std::any_of(game.all.begin(),game.all.end(),[](auto& e){return e.experimental;});
        const bool command=game.career.paint>=6||game.voyage.index>=10||game.career.elite>=10||game.convoy.enabled||game.directives.changed();
        const bool rare=std::any_of(std::begin(game.team),std::end(game.team),hasRareState)||
            std::any_of(game.pickups.begin(),game.pickups.end(),[](const Pickup& p){return p.rareEarths!=0;});
        const bool rebuilding=!game.buildReserve.empty()||std::any_of(game.all.begin(),game.all.end(),[](auto& e){
            return std::any_of(e.queue.begin(),e.queue.end(),[](auto& t){return t.replacement;});
        });
        const bool strategic=game.hasBattalions()||game.hasLiving()||game.hasDiplomacy();
        const uint32_t version=strategic?format:rebuilding?16:rare?15:game.botStyle.hasLessons()?14:adaptiveMatch(game)?13:command?12:
            large?11:combat?10:manifests?9:expanded?8:game.space.drops.enabled?7:expandedSettings(game)?6:5;
        out.version=version;
        out(version,slot);
        writeBody(out,game,extra,version);
        uint64_t sum=checksum(bytes);
        bytes.append(reinterpret_cast<const char*>(&sum),sizeof(sum));
        if(!replaceFile(path,bytes))return false;
        lastSeen[slot][bank]={true,sum};
        return true;
    }catch(...){return false;}
}

bool loadCheckpoint(Game& game,int slot,string& extra,int bank){
    try{
        auto snap=readFile(fileFor(slot,bank),slot);
        Archive<true> in{snap.bytes,snap.start,snap.version};
        Game restored;
        string session;
        readBody(in,restored,session,snap);
        game=std::move(restored);
        extra=std::move(session);
        lastSeen[slot][bank]={true,snap.sum};
        return true;
    }catch(...){return false;}
}

// Only local battle films and the local scenario editor use this block.
// These files never participate in profile migration or retire a save slot.
string battleFrame(const Game& g){
    try{
        string raw;
        Archive<false> out{raw,0,format,true};
        out(g.winner);out.blob(g.result,4096);
        writeBody(out,g,"",format);
        COMPRESSOR_HANDLE c=nullptr;
        string packed(raw.size()+1024,'\0');
        if(!CreateCompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,nullptr,&c))return {};
        SIZE_T n=0;
        bool ok=Compress(c,raw.data(),raw.size(),packed.data()+8,packed.size()-8,&n)!=0;
        CloseCompressor(c);
        if(!ok)return {};
        auto sum=checksum(raw);
        std::memcpy(packed.data(),&sum,8);
        packed.resize(n+8);
        return packed;
    }catch(...){return {};}
}

bool restoreFrame(Game& g,const string& packed,std::shared_ptr<const Game>* baseline){
    try{
        if(packed.size()<=8||packed.size()>maxBytes+1024)return false;
        Snapshot snap;snap.version=format;
        std::memcpy(&snap.sum,packed.data(),8);
        DECOMPRESSOR_HANDLE d=nullptr;
        if(!CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,nullptr,&d))return false;
        auto p=const_cast<char*>(packed.data()+8);
        SIZE_T n=0;
        Decompress(d,p,packed.size()-8,nullptr,0,&n);
        if(!n||n>maxBytes){CloseDecompressor(d);return false;}
        try{snap.bytes.resize(n);}catch(...){CloseDecompressor(d);return false;}
        bool ok=Decompress(d,p,packed.size()-8,snap.bytes.data(),n,&n)!=0;
        CloseDecompressor(d);
        require(ok&&n==snap.bytes.size()&&checksum(snap.bytes)==snap.sum);
        Archive<true> in{snap.bytes,0,format,true,baseline};
        Game restored=baseline&&*baseline?**baseline:Game{};
        string session,result;
        int winner=-1;
        in(winner);in.blob(result,4096);
        readBody(in,restored,session,snap);
        require(between(winner,-1,restored.players-1)||winner==restored.drawCode());
        restored.winner=winner;restored.result=std::move(result);
        g=std::move(restored);return true;
    }catch(...){return false;}
}

bool hasCheckpoint(int slot,int bank){
    try{
        readFile(fileFor(slot,bank),slot);
        return true;
    }catch(...){return false;}
}

void clearCheckpoint(int slot,int bank){
    try{
        auto path=fileFor(slot,bank);
        auto& seen=lastSeen[slot][bank];
        if(seen.known&&seen.sum!=readFile(path,slot).sum)return;
        if(DeleteFileW(path.c_str()))seen={};
    }catch(...){}
}
}
