// Included in ai.cpp after the wing dispatch helpers.
string negotiate(Game& g,int side,Parley proposal,int beacon,const vector<int>& selected){
    if(g.winner>=0||g.practice||g.bots[0]||side<=0||side>=g.players||!g.bots[side])
        return "Choose an active computer commander.";
    auto& pact=g.pact;
    if(proposal==Parley::Ceasefire){
        if(pact.active(g.ticks))return "A ceasefire is already in force.";
        if(pact.side)return "Wait for the diplomatic cooldown.";
        pact.side=side;
        pact.until=g.ticks+Pact::duration;
        // Retire direct attacks, including queued rally targets. Preserve
        // movement, building and repair orders on either side.
        for(auto& u:g.all)if(!u.side||u.side==side){
            auto enemy=[&](const Order& o){
                auto* target=g.get(o.focus);
                return target&&g.ceasefire(u.side,target->side);
            };
            auto remove=[&](auto& orders){
                orders.erase(std::remove_if(orders.begin(),orders.end(),enemy),orders.end());
            };
            remove(u.orders);
            remove(u.rally);
        }
        return {};
    }
    if(!g.ceasefire(0,side))return "Agree to a ceasefire with this commander first.";
    if(proposal==Parley::Gift){
        auto& bank=g.team[0].metal;
        if(bank<Pact::gift)return "You need 100 metal to send a shipment.";
        bank-=Pact::gift;
        g.team[side].metal+=Pact::gift;
        return {};
    }
    if(proposal!=Parley::Reinforce&&proposal!=Parley::Joint)return "Unknown request.";
    if(g.players<3)return "A joint operation needs a third side.";
    if(pact.sent())return "Only one detachment is available per ceasefire.";
    const bool joint=proposal==Parley::Joint;
    if(joint&&(beacon<0||beacon>=int(g.beacons.size())||g.beacons[beacon].owner<=0||
               g.beacons[beacon].owner==side))return "Pick an outpost controlled by a third side.";
    V goal=joint?g.beacons[beacon].p:g.nav.home(0);
    // Negotiate a destination, never a private contact or the player's
    // current HQ position. Both sides obey the same reachability checks.
    struct Move {Entity* unit;V slot;int eta;};
    vector<Move> aid,own;
    for(auto& u:g.all){
        if(u.side!=side&&(!joint||u.side||u.wing||
            std::find(selected.begin(),selected.end(),u.id)==selected.end()))continue;
        if(!responsive(g,u)||u.escort||u.carrier||u.orders.size()>1)continue;
        V slot;
        if(!canRespond(g,u,goal,Beacon::radius-1,&slot))continue;
        int eta=travelTicks(u,slot);
        if(u.side&&g.ticks+eta>=pact.until)continue;
        (u.side?aid:own).push_back({&u,slot,eta});
    }
    if(joint&&own.empty())return "Select available combat units from your own wing before opening Diplomacy.";
    if(aid.empty())return "Request declined. No detachment can reach that position in time.";
    std::stable_sort(aid.begin(),aid.end(),[](auto& l,auto& r){return l.eta<r.eta;});
    size_t used=0;
    for(auto& move:aid){
        auto& u=*move.unit;
        if(!g.command(u,move.slot,false,0,false,joint?beacon:-1))continue;
        u.setStance(joint?Stance::Attack:Stance::Defense);
        pact.squad[used++]=u.id;
        if(used==pact.squad.size())break;
    }
    if(!used)return "Request declined. No route is available.";
    pact.objective=joint?beacon:-1;
    for(auto& move:own)g.command(*move.unit,move.slot,false,0,false,beacon);
    return {};
}

void updatePact(Game& g){
    auto& p=g.pact;
    if(g.ticks==p.until){
        // Release the borrowed force back to its commander's strategy.
        for(int id:p.squad)if(auto* u=g.get(id);u&&u->side==p.side){
            u->orders.clear();
            u->setStance(Stance::Balanced);
        }
        p.squad={};p.objective=-1;
    }
    if(g.ticks>=p.until+Pact::cooldown)p={};
}
