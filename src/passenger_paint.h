    const char* seatName(Kind k){
        switch(k){
        case Tank:return "Tank";
        case Arty:return "Artillery";
        case Vanguard:return "Vanguard";
        case Salvager:return "Crawler";
        case Fortress:return "Fortress";
        default:return spec[k].name;
        }
    }
    string passengerList(const Cargo& seats){
        string result;
        for(auto k:passengerMenu){
            int n=int(std::count(seats.begin(),seats.end(),k));
            if(!n)continue;
            if(!result.empty())result+="   /   ";
            result+=num(n)+"\xc2\xa0"+seatName(k);
        }
        return result;
    }
    void passengerPicker(){
        auto& pick=a.passengers;
        auto* site=a.first();
        if(!site)return;
        const auto& seats=pick.seats;
        int capacity=transportSeats(pick.vehicle),used=int(seats.size());
        bool ship=pick.vehicle==LandingShip,batch=pick.editingBatch;
        auto& team=a.game.team[0];
        TrainingOrder job{pick.vehicle,0,false,0,used!=0,0,seats};
        float x=(a.v.w-944)*.5f,y=(a.v.h-586)*.5f,left=x+24,right=x+516;
        box({0,0,a.v.w,a.v.h},0x030a12,.78f);
        box({x,y,944,586},panel,1,5);outline({x,y,944,586},edge);
        box({x,y,944,4},ice);
        text(left,y+29,string(ship?"NAVAL YARD":"AIRFIELD")+(batch?"     /     EDIT BATCH":"     /     PASSENGERS")+"     /     MATCH PAUSED",13,ice,2);
        text(left,y+62,ship?"Landing carrier":"Assault dropship",30,white,3);
        btn({x+794,y+25,126,38},CargoCancel,"Cancel    Esc");
        text(left,y+103,"LAND VEHICLES",13,muted,2);
        text(left+190,y+103,"1 - 7   Add      /      Shift + number   Fill",13,muted,1,276,2);
        for(int i=0;i<int(std::size(passengerMenu));++i){
            auto k=passengerMenu[i];
            float row=y+122+54.f*i;
            int count=int(std::count(seats.begin(),seats.end(),k));
            bool tech=heavy(k)&&!team.core,canAdd=used<capacity&&(!tech||batch);
            Rect label{left,row,262,50};
            box({left,row,468,50},deep,.95f,2);
            if(canAdd&&label.has(a.mouse))box(label,0x213e51);
            center({left+19,row+25},num(i+1),16,canAdd?ice:dim,4,30);
            text(left+41,row+15,spec[k].name,15,tech?muted:white,2,210);
            string price=num(spec[k].cost)+" M    "+num(drain(k))+" P    "+num(spec[k].seconds)+"s";
            text(left+41,row+35,price+(tech?"     TECH CORE":""),12,tech?gold:muted,1,219);
            if(canAdd)a.buttons.push_back({label,CargoAdd+i,{}});
            auto control=[&](float offset,float width,int id,const string& title,bool enabled,int size){
                Rect b{left+offset,row+9,width,32};
                if(enabled)btn(b,id,title,{},false,size);
                else center({b.x+width/2,row+25},title,size,dim,2,width);
            };
            control(266,36,CargoMinus+i,"-",count>0,20);
            center({left+325,row+25},num(count),18,count?ice:dim,3,40);
            control(347,36,CargoAdd+i,"+",canAdd,19);
            control(394,64,CargoFill+i,"Fill",canAdd,13);
        }
        text(right,y+103,"ABOARD     "+num(used)+" / "+num(capacity),14,ice,2);
        text(right+133,y+103,"Click a seat to remove a vehicle",13,muted,1,271,2);
        float rowHeight=ship?44.f:88.f;
        for(int i=0;i<capacity;++i){
            Rect seat{right+206.f*(i%2),y+122+rowHeight*(i/2),198,rowHeight-6};
            bool filled=i<used,hot=filled&&seat.has(a.mouse);
            box(seat,hot?0x413033:filled?0x193948:deep,1,2);outline(seat,hot?red:filled?ice:edge,.70f);
            float cy=seat.y+seat.h/2;
            text(seat.x+12,cy,"0"+num(i+1),13,filled?ice:dim,4);
            text(seat.x+44,cy,filled?seatName(seats[i]):"Empty",15,filled?white:dim,2,126);
            if(filled){
                center({seat.x+178,cy},"x",16,hot?red:muted,2,28);
                a.buttons.push_back({seat,CargoSeat+i,{}});
            }
        }
        btn({right,y+305,198,34},CargoDefault,"Tanks + flak    R",{},false,13);
        btn({right+206,y+305,198,34},CargoClear,"Clear all    C",{},false,13);
        text(right,y+370,"PER TRANSPORT    /    PASSENGERS INCLUDED",13,muted,2);
        float duration=ceilf(job.seconds()/a.game.trainingRate(*site));
        text(right,y+402,num(job.cost())+" M",24,gold,3,134);
        text(right+144,y+402,num(job.power())+" P",24,green,3,115);
        text(right+271,y+402,num(duration)+"s",24,white,3,123);
        text(right,y+426,"Metal",13,muted);text(right+144,y+426,"Power",13,muted);
        text(right+271,y+426,"Build time",13,muted);
        string tip=pick.warning;
        if(tip.empty()&&job.needsCore()&&!team.core)tip="A Tech Core is required to train this mix.";
        if(tip.empty()&&!batch){
            bool metal=job.cost()>team.metal,power=job.power()>team.freePower();
            if(metal||power)tip=string("Will wait for ")+(metal&&power?"metal and power.":metal?"metal.":"more power.");
        }
        text(right,y+472,!tip.empty()?tip:batch?"Applies to every loaded transport in this batch.":
            used?"Right-click dry land after launch to unload.":"Add vehicles or launch an empty transport.",14,tip.empty()?muted:gold,1,405);
        box({left,y+515,896,1},edge);
        int copies=batch?max(1,a.planner.mix[loadedSlot(site->k)]):pick.count;
        text(left,y+549,copies>1?num(copies)+" transports    /    "+num(copies*job.cost())+" M    "+num(copies*job.power())+" P":
            "Backspace   Undo last seat",14,muted,1,460);
        if(!batch&&used)btn({right,y+530,165,40},CargoEmpty,"Build empty    E");
        string label=batch?"Use in batch":used?"Queue loaded":"Queue empty";
        btn({right+174,y+530,230,40},CargoConfirm,label+(copies>1?" x"+num(copies):"")+"    Enter",{},true,15);
    }
