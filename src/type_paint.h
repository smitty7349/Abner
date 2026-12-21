float unitTypes(float top){
    auto& g=a.game;
    if(a.selected!=a.typeSubset){
        a.typeSource.clear();a.typeSubset.clear();
    }
    bool back=!a.typeSource.empty();
    if(!back&&a.selected.size()<2){a.typePage=0;return top;}
    std::array<int,MeshCount> local{},deployed{};
    vector<Kind> types;
    for(int n:a.selected)if(auto* u=g.get(n);u&&!u->side&&u->up()){
        if(!local[u->k]++)types.push_back(u->k);
    }
    if(types.empty())return top;
    if(types.size()==1&&!trainedUnit(types.front())&&!back)return top;
    for(auto& u:g.all)if(!u.side&&u.up())++deployed[u.k];
    int pages=(int(types.size())+3)/4;
    a.typePage=clamp(a.typePage,0,pages-1);
    bool single=types.size()==1;
    bool batch=single&&a.selected.size()>1&&trainedUnit(types.front());
    int rows=min(4,int(types.size())-a.typePage*4);
    Rect bg{15,top,342,40.f+rows*32+(batch?43:0)};
    box(bg,deep,.97f,3);
    text(26,top+17,single?"UNIT TYPE":"FILTER SELECTION",13,ice,2);
    if(back)btn({202,top+4,145,26},TypeBack,"Back to group","Restore the original selection",false,13);
    else if(pages>1){
        if(a.typePage>0)btn({215,top+4,32,25},TypePrev,"<","Previous types");
        center({269,top+17},num(a.typePage+1)+" / "+num(pages),13,muted);
        if(a.typePage+1<pages)btn({295,top+4,49,25},TypeNext,"Next","More unit types",false,12);
    }else text(214,top+17,"ON MAP",12,muted,2,128,2);
    for(int row=0;row<rows;++row){
        auto k=types[a.typePage*4+row];
        float y=top+33+32*row;
        Rect r1{25,y,211,28};
        box(r1,r1.has(a.mouse)&&!single?0x23526b:panel);
        text(35,y+14,spec[k].name,14,white,2,155);
        text(189,y+14,num(local[k]),14,ice,4,37,2);
        if(!single)a.buttons.push_back({r1,TypeOnly+k,string("Select only these ")+num(local[k])+" in the current group"});
        btn({243,y,104,28},TypeEverywhere+k,"All   "+num(deployed[k]),"Select every deployed "+string(spec[k].name)+" on the map",false,13);
    }
    if(batch){
        auto total=a.selectedUpgrades(false);
        float y=top+rows*32+38;
        if(total.count){
            string price=num(total.cost)+" M";
            if(total.crystals)price+="  "+num(total.crystals)+" C";
            btn({25,y,total.pending?209.f:322.f,33},UpgradeSelected,
                (total.pending?"Upgrade ":"Upgrade selected   ")+num(total.count)+"    /    "+price,
                "Ctrl+U upgrades eligible selected units one tier. Unpaid upgrades wait.",true,13);
        }else{
            auto* lead=a.first();
            string reason=lead?g.upgradeBlock(*lead):"";
            text(28,y+16,total.pending?"Waiting for resources":reason,14,muted,1,total.pending?205.f:310.f);
        }
        if(total.pending)btn({239,y,108,33},CancelSelected,"Cancel   "+num(total.pending),"Cancel only these pending upgrades",false,13);
    }
    a.buttons.push_back({bg,0,"Choose a type within the group, or All to select that type across the map."});
    return top+bg.h+7;
}
