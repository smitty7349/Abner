// Included by main.cpp. Keep the end-turn preview until an order changes it.
// The inspector and the neighborhood list use the same confirmation row.
void Client::duneButton(Rect area,int site,int item){
    const auto& field=w.tiles[site];
    bool built=item==Road?field.road():field.improvement==item;
    bool replace=item!=Road&&field.improvement!=NoWork&&field.improvement!=Road&&!built;
    string why=check(w,Improve,selection,item,site);
    string tip=item==Quarry&&field.resource==DuneGold?"+2 ore and +3 credits while gold lasts":benefits[item];
    if(built)tip="Already built. "+tip;
    else if(!why.empty())tip=why+". "+tip;
    else if(replace)tip="Replace "+string(workNames[field.improvement])+" for 8 credits. "+tip+". Review before committing.";
    Fn build;
    if(why.empty())build=[this,site,item,replace]{
        if(replace){
            if(panel!=Works)show(Works);
            replaceSite=site;replaceProject=item;
            return;
        }
        replaceSite=-1;
        if(panel!=Works){order(Improve,selection,item);return;}
        auto error=act(w,Improve,selection,item,site);
        toast(error.empty()?w.log[w.active].front():error);
        worksForecast=workerPlans(w);
    };
    button(area,workNames[item],build,build?2:0,tip,14);
}

void Client::toggleAuto(bool local){
    string why=local?toggleWorkers(w,selection):toggleAllWorkers(w);
    if(!why.empty()){toast(why);return;}
    if(panel==Works||panel==ReviewMoves)worksForecast=workerPlans(w);
    if(local){
        const auto& town=w.tiles[workerCity(w,selection)];
        toast(cityName(town)+(town.autoWorkers?" workers will follow city jobs at turn end.":" workers now wait for orders."));
    }else toast(allWorkersAuto(w,w.active)?"Auto on in all cities. Crews improve owned land and water at turn end. Held workers wait.":"Auto off in all cities. Workers now wait for orders.");
}

void Client::cityWorks(){
    const int src=selection;
    if(!w.inside(src)||w.tiles[src].side()!=w.active||(!w.tiles[src].pop&&!w.tiles[src].workers)){
        text(230,246,960,"Select one of your cities or a group of workers.",19,muted);
        return;
    }
    const auto& crew=w.tiles[src];
    const int city=workerCity(w,src);
    const bool aid=worksPage>0&&city>=0;
    const string name=city<0?"Field crew":cityName(w.tiles[city]);
    text(230,235,470,name+"    /    Hex "+num(w.hexNumber(src)),23,paper,2);
    button({701,216,154,39},"Local works",[this]{worksPage=0;},aid?0:2);
    button({865,216,150,39},"Supplies",city>=0?Fn([this]{worksPage=1;}):Fn{},aid?2:0,
        city>=0?"Inspect automatic road support or send food from "+name+".":"Choose workers on your own land or select a city.");
    const bool wartime=city>=0&&inWarMode(w,w.tiles[city]);
    button({1025,216,185,39},wartime?"War jobs":city>=0?string("Jobs   /   ")+jobs[w.tiles[city].jobs]:"City jobs",
        city>=0?Fn([this,city]{focus(city);show(Labor);}):Fn{},0,
        wartime?"War mode manages jobs. View your saved assignment.":city>=0?"Change how "+name+" allocates labor and prioritizes automatic builds.":"Choose a city first.",15);

    // The final argument of Improve is a site, independent of the selected troop type.
    auto issue=[this](Action a,int origin,int item,int site=-1){
        auto error=act(w,a,origin,item,site);
        if(!error.empty()){toast(error);return;}
        toast(w.log[w.active].front());
        if(w.winner>=0){enter();saveTurn();return;}
        worksForecast=workerPlans(w);
    };
    if(aid){
        const auto& town=w.tiles[city];
        text(230,287,980,name+" stores "+num(town.food)+" food    /    "+num(w.ap)+" civic orders left    /    Send 5 food for 1 order.",18,gold,1);
        const auto plan=roadPlan(w,w.active);
        const auto& aidHere=plan[city];
        string summary=aidHere.partners?"Road partners "+num(aidHere.partners)+"    /    "+name+"    "+sign(aidHere.food)+" food    "+sign(aidHere.work)+" work":"No road partners. Pave an unbroken route between cities on your land.";
        text(230,317,980,summary,16,aidHere.partners?mint:muted,1);
        std::vector<int> townsHere;
        for(int j=0;j<N;++j)if(j!=city&&w.tiles[j].owner==w.active&&w.tiles[j].pop)townsHere.push_back(j);
        if(townsHere.empty()){
            text(230,439,980,"Found another city to share food.",24,paper,2,1);
            return;
        }
        constexpr int perPage=7;
        const int count=int(townsHere.size()),pages=(count+perPage-1)/perPage;
        worksPage=clamp(worksPage,1,pages);
        text(246,357,230,"DESTINATION",14,muted,1);
        text(485,357,170,"FOOD STORED",14,muted,1);
        text(660,357,122,"PER TURN",14,muted,1);
        text(788,357,239,"ROAD AID    /    FOOD, WORK",14,muted,1);
        for(int r=0;r<perPage;++r){
            int idx=(worksPage-1)*perPage+r;
            if(idx>=count)break;
            int dst=townsHere[idx];
            const auto& dest=w.tiles[dst];
            float y=376+49.f*r;
            if(!(r%2))box({230,y,980,47},navy);
            text(246,y+23,232,cityName(dest)+"   /   Pop "+num(dest.pop),16,paper,1);
            text(485,y+23,166,num(dest.food)+" / "+num(growth(dest)),16,paper);
            int rate=output(w,dst).food;
            text(660,y+23,119,sign(rate),17,rate<0?red:mint,1);
            string why=check(w,SendFood,city,dst);
            string state=why.empty()?"Ready":!w.ap?"No civic orders":!connected(w,city,dst)?"No route":why;
            const auto& aidTo=plan[dst];
            string aidLine=aidTo.partners?sign(aidTo.food)+" food    "+sign(aidTo.work)+" work":"No road partners";
            text(788,y+23,239,aidLine,15,aidTo.partners?mint:muted,1);
            Fn send;
            if(why.empty())send=[issue,city,dst]{issue(SendFood,city,dst);};
            button({1041,y+5,158,37},send?"Send 5 food":state,send,send?2:0,
                send?name+" will have "+num(town.food-5)+" food left.":why,15);
        }
        text(pages>1?657.f:230.f,738,pages>1?550.f:980.f,"Roads automatically share up to 3 spare food and 3 work per city. Plus receives, minus sends. Manual food can also travel by owned land or working ports.",15,muted,0,0,51);
        if(pages>1){
            button({230,735,146,42},"Previous",worksPage>1?Fn([this]{--worksPage;}):Fn{});
            text(376,756,122,num(worksPage)+" / "+num(pages),16,paper,1,1);
            button({498,735,146,42},"Next",worksPage<pages?Fn([this]{++worksPage;}):Fn{});
        }
        return;
    }

    const bool automatic=city>=0&&w.tiles[city].autoWorkers;
    const bool nationwide=allWorkersAuto(w,w.active);
    const WorkerSummary all(worksForecast),local(worksForecast,city);
    string schedule;
    if(automatic){
        for(int k=Crops;k<ImprovementCount;++k)if(local.counts[k])schedule+=num(local.counts[k])+" "+workNames[k]+"   ";
        if(local.counts[NoWork])schedule+=num(local.counts[NoWork])+" Assist   ";
        if(local.travel)schedule+=num(local.travel)+" en route   ";
        schedule=schedule.empty()?"No work scheduled for this city.":"Here    /    "+schedule+num(local.credits())+" cr";
    }else schedule=city<0?"Use Auto all to send field crews to reachable sites.":"City Auto is off. Use Auto all for nationwide crews and fisheries.";
    box({230,269,980,66},slate);
    bool longList=schedule.size()>70;
    text(246,288,600,longList?"Here    /    "+local.orders()+"    /    "+num(local.credits())+" cr":schedule,15,automatic?mint:paper,1);
    text(246,315,600,"All cities at turn end    /    "+all.orders()+"    /    "+num(all.credits())+" of "+num(w.civ[w.active].money)+" credits",15,muted);
    hits.push_back({{246,269,600,66},nullptr,longList?schedule:autoHelp});
    button({854,281,156,42},automatic?"City Auto on":"City Auto off",city>=0?Fn([this]{toggleAuto(true);}):Fn{},automatic?2:0,
        city<0?"Choose a city or workers in its district.":"Toggle automatic projects for "+name+" only. Held workers wait.");
    button({1020,281,178,42},nationwide?"All cities on    O":"Auto all    O",[this]{toggleAuto();},nationwide?2:0,autoHelp);

    string available=crew.workers?num(crew.workers)+(crew.workers==1?" worker":" workers")+" here    /    "+
        num(buildsLeft(crew))+" of "+num(3*crew.workers)+" builds left":"No workers here. Select a nearby crew or train workers.";
    text(230,358,580,available,17,gold,1);
    text(817,358,393,"Builds cost 8 credits. Travel and assists are free.",15,muted,0,2);
    auto sites=w.nearTiles(src);
    sites.insert(sites.begin(),src);
    int row=0;
    for(int j:sites){
        if(!w.inside(j))continue;
        const auto& t=w.tiles[j];
        if(t.owner!=w.active&&!(t.camp==w.active&&t.workers))continue;
        int dyHex=j/Cols-src/Cols;
        bool east=w.deltaX2(src,j)>0;
        string dir=j==src?"Here":dyHex<0?(east?"NE":"NW"):dyHex>0?(east?"SE":"SW"):(east?"East":"West");
        float y=380+55.f*row++;
        box({230,y,980,51},j==src?slate:navy);
        text(244,y+15,74,dir,16,j==src?mint:paper,1);
        text(244,y+36,74,"#"+num(w.hexNumber(j)),14,muted,3);
        string label=t.pop?cityName(t):terrainNames[t.terrain];
        if(!t.pop&&t.resource)label+="   /   "+string(resourceNames[t.resource]);
        if(!t.pop&&!t.disaster&&t.resource==DuneGold)label+=t.improvement==Quarry?"   +5 cr":"   +2 cr";
        if(!t.pop&&!t.disaster&&t.resource==DuneOasis)label+=t.improvement==Crops?"   +4 food":"   +2 food";
        int project=activeProject(w,t);
        string info=t.pop?projects[project].name:t.owner<0?"Neutral land":t.terrain==6&&!t.improvement?"Open water":workNames[t.improvement];
        if(t.pop&&project)info+="   "+num(activeWork(w,t))+" / "+num(workCost(w,project));
        if(t.paved)info+=" + road";
        if(t.raid)info+="   /   Raided";
        if(t.disaster)info+="   /   Storm";
        text(319,y+15,217,label,16,paper,1);
        text(319,y+36,217,info,14,t.disaster?red:muted);
        if(t.workers&&j!=src)button({538,y+7,107,37},"Crew "+num(t.workers),[this,j]{
            focus(j);detachment=Worker;show(Works);
        },0,"Use these workers. "+num(buildsLeft(t))+" builds left.",15);
        if(t.owner<0){
            text(667,y+25,525,"Claim this land to build here.",16,muted);
        }else if(t.terrain==6){
            string why=check(w,Improve,src,Fishery,j);
            button({661,y+7,185,37},t.improvement==Fishery?"Fishery built":"Build fishery",why.empty()?Fn([issue,src,j]{issue(Improve,src,Fishery,j);}):Fn{},2,why.empty()?benefits[Fishery]:why);
            text(865,y+25,325,"+2 food   /   No Navigation required",15,mint);
        }else if(t.pop){
            string why=check(w,Assist,src,j);
            int gain=why.empty()?min(3,workCost(w,t.project)-t.works):3;
            Fn help;
            if(why.empty())help=[issue,src,j]{issue(Assist,src,j);};
            button({661,y+7,157,37},"Assist   +"+num(gain)+" work",help,help?2:0,help?"Use one build to speed up construction. No credits spent.":why,15);
            button({829,y+7,173,37},"City production",[this,j]{focus(j);show(Industry);},0,"Choose a city building to assist.",15);
            button({1013,y+7,185,37},"Train units",[this,j]{focus(j);show(Train);},0,"Train workers or troops in "+cityName(t)+".",15);
        }else if(t.terrain==3&&j==replaceSite){
            string change=string(workNames[t.improvement])+" to "+workNames[replaceProject]+"?";
            text(667,y+15,300,change,16,gold,1);
            text(667,y+36,300,t.paved?"8 credits   /   Road stays":"8 credits   /   Removes existing project",14,muted);
            button({975,y+7,105,37},"Cancel",[this]{replaceSite=-1;},0,"Keep the current improvement.",15);
            button({1090,y+7,108,37},"Replace",[this,issue,src,j]{
                replaceSite=-1;
                issue(Improve,src,replaceProject,j);
            },1,"Replace the current improvement for 8 credits. "+string(benefits[replaceProject]),15);
        }else if(t.terrain==3){
            int slot=0;
            for(int item:{Crops,Quarry,TradingPost,SolarFarm,Road})
                duneButton({661+109.f*slot++,y+7,101,37},j,item);
        }else{
            for(int k=Crops;k<=Road;++k){
                bool built=k==Road?t.road():t.improvement==k;
                string why=check(w,Improve,src,k,j);
                Fn build;
                if(why.empty())build=[issue,src,j,k]{issue(Improve,src,k,j);};
                button({661+137.f*(k-Crops),y+7,126,37},string(workNames[k])+(built?" built":""),build,build?2:0,
                    built?"Already built. "+string(benefits[k]):build?benefits[k]:why,15);
            }
        }
    }
    text(230,781,980,"3 builds and 1 move per worker. Auto adds roads to improved land and builds fisheries from shore. Held workers wait.",15,muted);
}
