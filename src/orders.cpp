#include "game.h"

namespace riven {
void Game::steer(Entity& e,V dest,float stop){
    if(dist(e.p,dest)<=stop)return;
    V d=nav.next(e.p,dest,e.type().domain)-e.p;
    if(sq(d)<.00001f)return;
    float delta=remainderf(atan2f(d.x,-d.z)-e.face,pi*2);
    e.face+=clamp(delta,-.31f,.31f);
    float speed=e.type().speed;
    if(!e.plane()){
        auto tile=nav.tiles[nav.cell(e.p)];
        bool water=tile==Surface::Water||tile==Surface::Shoal;
        if((e.type().domain==Sea)==water)speed*=rule(tile).speed;
    }
    e.p=nav.bounds(e.p+norm(d)*min(speed*dt,len(d)),1.5f);
    e.moving=true;
}
void Game::shuttle(Entity& e){
    int count=0;
    for(auto& a:all)if(a.carrier==e.id)++count;
    if(count){
        steer(e,e.drop,1);
        if(dist(e.p,e.drop)<1.3f){
            for(auto& a:all)if(a.carrier==e.id){
                a.carrier=0;
                a.p=nav.snap(e.drop+unit(a.id*2.4f)*2.5f,Land,nav.island(e.drop));
            }
            e.returning=true;
        }
        return;
    }
    if(!e.orders.empty()){e.fetch=0;e.returning=false;return;}
    Entity* target=get(e.fetch);
    if(!target||!target->waits(nav)||!target->up()){
        target=nullptr;e.fetch=0;
        float best=1e8f;
        for(auto& a:all)if(a.side==e.side&&a.up()&&a.waits(nav)){
            bool taken=false;
            for(auto& b:all)if(b.fetch==a.id&&b.id!=e.id)taken=true;
            float d=sq(a.p-e.p);
            if(!taken&&d<best){target=&a;best=d;}
        }
    }
    if(!target){
        if(e.returning){steer(e,e.pickup,1);if(dist(e.p,e.pickup)<1.1f)e.returning=false;}
        return;
    }
    e.fetch=target->id;e.pickup=target->p;e.returning=false;
    steer(e,e.pickup,1);
    if(dist(e.p,e.pickup)>1.3f)return;
    e.drop=target->orders.front().p;
    for(auto& a:all)if(a.side==e.side&&a.up()&&a.waits(nav)&&dist(e.p,a.p)<9&&
                      nav.island(a.orders.front().p)==nav.island(e.drop)){
        a.carrier=e.id;
        if(++count==4)break;
    }
    e.fetch=0;
}
bool Game::idle(const Entity& e)const{
    if(mode==MatchMode::Flags&&flags[!e.side].carrier==e.id)return false;
    if(!e.mobile()||!e.up()||e.reboot||e.moving||e.fetch||e.returning||e.cd>0||
        !e.orders.empty()||!e.queue.empty())return false;
    if(e.k==Ferry||e.builds())for(auto& other:all){
        if(other.hp<=0)continue;
        if(other.carrier==e.id)return false;
        if(other.progress<1&&other.builder==e.id&&dist(e.p,other.p)<6)return false;
    }
    return true;
}
void Game::walk(Entity& e){
    e.moving=false;
    if(e.k==Ferry){shuttle(e);if(e.fetch||e.returning||e.orders.empty())return;
        for(auto& a:all)if(a.carrier==e.id)return;
    }
    if(e.k==Bomber&&e.returning){
        Entity* pad=nullptr;
        for(auto& f:all)if(f.side==e.side&&f.up()&&(f.k==Field||f.k==Leviathan)&&(!pad||sq(f.p-e.p)<sq(pad->p-e.p)))pad=&f;
        if(pad){
            steer(e,pad->p,2.5f);
            if(dist(e.p,pad->p)<3&&e.cd<=0)e.returning=false;
        }
        return;
    }
    if(e.orders.empty())return;
    auto& o=e.orders.front();
    Entity* a=get(o.focus);
    if(o.focus&&!a){e.orders.pop_front();return;}
    float stop=1.2f;
    if(a){
        if(e.k==Engineer&&a->side==e.side&&a->mobile()&&a->id!=e.id){
            // Stay with a moving ally. A following waypoint releases the escort at full HP.
            stop=max(3.8f,a->type().size+1);
            if(a->up()&&a->hp<a->type().hp&&dist(e.p,a->p)<=stop+1.5f){
                a->hp=min(a->type().hp,a->hp+dt*9);
                a->repairFlash=e.repairFlash=.24f;
            }
        }else if(o.construction){
            if(a->progress>=1){e.orders.pop_front();return;}
            stop=dist(e.p,a->p)<6?3.5f:0.f;
        }else if(a->side==e.side)stop=max(4.f,a->type().size+e.type().size);
        else if(seen(*a,e.side)==2){
            if(!canHit(e,*a)){e.orders.pop_front();return;}
            // The navigation goal may be on another shoreline. Only the
            // actual distance to the contact determines whether to stop.
            if(dist(e.p,a->p)<=e.type().range)return;
            stop=0;
        }
        else a=nullptr;
        if(a)o.p=nav.snap(a->p,e.type().domain);
    }
    if(e.waits(nav))return;
    if(o.beacon>=0){
        const auto& b=beacons[o.beacon];
        if(dist(e.p,b.p)<=Beacon::radius){
            if(b.owner==e.side&&b.scoring())e.orders.pop_front();
            else steer(e,o.p,stop);
            return;
        }
        stop=min(stop,max(.05f,Beacon::radius-dist(b.p,o.p)-.2f));
    }
    if(dist(e.p,o.p)<=stop+.15f){
        if(a){
            if(a->side!=e.side){e.orders.pop_front();return;}
            if(!a->mobile()&&!o.construction){
                bool service=a->k==Depot||(e.plane()&&(a->k==Field||a->k==Leviathan));
                if(!service||e.hp>=e.type().hp||dist(e.p,a->p)>repairRadius(a->k))
                    e.orders.pop_front();
                return;
            }
            // A final escort persists. A visit followed by more work ends on
            // arrival, after any repairs or construction have finished.
            if(e.orders.size()>1&&a->progress>=1&&
                !(e.k==Engineer&&a->mobile()&&a->hp<a->type().hp))e.orders.pop_front();
        }else{
            Order done=o;e.orders.pop_front();
            if(done.patrol&&!e.orders.empty()&&std::all_of(e.orders.begin(),e.orders.end(),
                [](auto& step){return step.patrol;}))e.orders.push_back(done);
        }
    }else steer(e,o.p,stop);
}
TargetClass Game::targetClass(const Entity& e)const{
    if(e.plane())return InAir;
    if(e.k==Sub)return Submerged;
    if(e.type().domain==Sea)return OnWater;
    if(!e.mobile())return e.wet?OnWater:OnLand;
    if(e.type().domain!=Land&&nav.depth[nav.cell(e.p)]<0)return OnWater;
    return OnLand;
}
bool Game::canHit(const Entity& a,const Entity& b) const {
    return a.side!=b.side&&a.up()&&b.active()&&b.reboot<=0&&a.reboot<=0&&
        (targets(a.k,a.wet)&targetClass(b))!=0;
}
Entity* Game::protector(const Entity& b){
    // Only one emitter can take a hit. Overflow goes to hull even in an overlap.
    Entity* best=nullptr;
    for(auto& e:all)if(e.shield>0&&e.up()&&e.side==b.side&&(!best||best->shield<e.shield)){
        float radius=shieldRadius(e.k);
        if(sq(e.p-b.p)<=radius*radius)best=&e;
    }
    return best;
}
void Game::hit(Entity& b,float amount){
    if(b.hp<=0||b.reboot>0)return;
    if(b.mobile()&&!b.plane()&&b.type().domain!=Sea)amount*=nav.terrain(b.p).damage;
    if(auto* field=protector(b)){
        float stopped=min(amount,field->shield);
        field->shield-=stopped;amount-=stopped;
        field->shieldDelay=6;
        field->absorbed=b.absorbed=.44f;
        if(amount<=0)return;
    }
    if(b.stance==Stance::Defense)amount*=.9f;
    b.hp-=amount;b.hit=.13f;
    if(b.hp>0)return;
    if(b.side==0||b.sight==2)fx.push_back({b.p,b.p,airY(b.k),b.type().size,.64f,.64f,b.side,true});
    if(b.k==HQ&&(time<opening||timed()||practice)){
        // Emergency recall keeps early losses recoverable. Keep the queue and
        // grid intact, and pause movement, construction and combat for 20s.
        b.hp=b.type().hp;b.reboot=practice?20.f:clamp(recoveryLimit()-time,0.f,20.f);b.p=nav.home(b.side);
        b.orders.clear();b.moving=false;
        return;
    }
    if(b.k==Power&&b.progress>=1)
        for(auto& a:all)if(a.active()&&!a.plane()&&sq(b.p-a.p)<81)hit(a,395);
    if(b.k==Ferry)
        for(auto& a:all)if(a.carrier==b.id)a.hp=0;
}
void Game::fight(Entity& e){
    if(e.cd>0||!e.type().damage||(e.k==Bomber&&e.returning))return;
    int focus=e.orders.empty()?0:e.orders.front().focus;
    Entity* target=nullptr;
    float best=1e9f,r=e.type().range;
    for(auto& a:all){
        if(!a.active()||a.side==e.side||seen(a,e.side)!=2||!canHit(e,a))continue;
        float d=sq(a.p-e.p);
        if(d>r*r)continue;
        float rank=d;
        if(e.k==Cruiser&&a.plane())rank-=600;
        if(a.k==Sub)rank-=500;
        if(e.k==Bomber&&!a.mobile())rank-=500;
        if(a.id==focus)rank-=10000;
        if(rank<best){best=rank;target=&a;}
    }
    if(!target)return;
    auto& a=*target;
    if(!e.moving&&!e.fixed)e.face=atan2f(a.p.x-e.p.x,e.p.z-a.p.z);
    e.cd=e.type().delay;
    if(!e.side||!a.side||(e.sight==2&&a.sight==2))
        fx.push_back({e.p,a.p,airY(e.k)+1,airY(a.k)+.65f,.17f,.17f,e.side,false});
    float dmg=strikeDamage(e,a);
    if(e.k==Bomber){
        e.returning=true;
        for(auto& b:all)if(b.id!=a.id&&sq(a.p-b.p)<20&&canHit(e,b))hit(b,dmg*.52f);
    }
    hit(a,dmg);
}
float strikeDamage(const Entity& e,const Entity& a){
    float dmg=e.type().damage*(e.stance==Stance::Attack?1.1f:1.f);
    if((e.k==Ship||e.k==Arty||e.k==Bomber)&&!a.mobile())dmg*=1.55f;
    if((e.k==Ship||e.k==Arty)&&a.moving&&a.type().speed>6)dmg*=.38f;
    if(e.k==Cruiser&&!a.plane())dmg*=.48f;
    if((e.k==Gunship&&(a.k==Tank||a.k==Arty))||(e.k==Boat&&a.k==Sub)||
       (e.k==Sub&&(a.k==Ship||a.k==Cruiser))||(e.k==Raider&&(a.k==Mine||a.k==Arty)))dmg*=1.7f;
    return dmg;
}
void Game::step(){
    if(winner>=0)return;
    time=(++ticks)*dt;
    pickups.erase(std::remove_if(pickups.begin(),pickups.end(),[&](auto& p){return p.until<=time;}),pickups.end());
    for(auto& a:fx)a.time-=dt;
    fx.erase(std::remove_if(fx.begin(),fx.end(),[](auto& a){return a.time<=0;}),fx.end());
    if(ticks%3==1)scan();
    economy();
    for(int s=0;s<players;++s){
        team[s].metal+=team[s].income*dt;
        if(!practice&&bots[s]&&time>=team[s].think)bot(s);
    }
    size_t start=all.size();
    for(size_t i=0;i<start;++i){
        Entity& e=all[i];
        if(!e.active())continue;
        e.hit=max(0.f,e.hit-dt);e.cd-=dt;
        e.repairFlash=max(0.f,e.repairFlash-dt);
        e.absorbed=max(0.f,e.absorbed-dt);
        if(shieldMax(e.k)>0&&e.up()){
            if(e.shieldDelay>0)e.shieldDelay=max(0.f,e.shieldDelay-dt);
            else e.shield=min(shieldMax(e.k),e.shield+dt*(e.k==ShieldHub?40:20));
        }
        if(e.reboot>0){
            e.reboot=!practice&&time>=recoveryLimit()?0.f:max(0.f,e.reboot-dt);
            if(e.reboot>0)continue;
        }
        if(e.mobile()){
            bool working=!e.orders.empty();
            walk(e);
            if(working&&e.orders.empty())e.finishedTick=ticks;
            clearGround(e);
        }
        if(!e.mobile()||producer(e.k))industry(e);
    }
    // Finish the production tick before resolving losses and the next power budget.
    for(size_t i=0;i<start;++i)if(all[i].up())fight(all[i]);
    // Short separation impulses keep a group readable when it reaches a shared target.
    for(auto& a:all)if(a.up()&&a.mobile()){
        V push{};
        for(auto& b:all)if(b.id!=a.id&&b.active()&&a.plane()==b.plane()){
            V v=a.p-b.p;
            float r=(a.type().size+b.type().size)*.9f;
            if(sq(v)<r*r){
                float d=len(v);
                push+=(d<.001f?unit(a.id*1.85f):v/d)*(r-d);
            }
        }
        V n=nav.bounds(a.p+norm(push)*min(.19f,.24f*len(push)),1.5f);
        if(nav.ok(nav.cell(n),a.type().domain))a.p=n;
    }
    all.erase(std::remove_if(all.begin(),all.end(),[](auto& a){return a.hp<=0;}),all.end());
    score();
}
}
