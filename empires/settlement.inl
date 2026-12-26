// Preview only what this seat can see. The Settle order checks the actual
// spacing, including cities hidden from the player's map.
static std::string settlementHint(const World& w,int i){
    if(!visible(w,w.active,i))return {};
    const auto& site=w.tiles[i];
    if(site.terrain==6)return "Cities need land. A nearby shore can support a port.";
    if(site.pop)return "A city already stands here.";
    if(site.side()!=w.active&&!site.openLand())return "Choose your own land or unoccupied neutral ground.";
    bool fog=false,port=site.terrain==4;
    int open=0;
    for(int y=i/Cols-2;y<=i/Cols+2;++y)for(int x=i%Cols-2;x<=i%Cols+2;++x){
        if(y<0||y>=w.rows||x<0||x>=w.cols)continue;
        int j=y*Cols+x,d=distance(i,j);
        if(!d||d>2)continue;
        if(!visible(w,w.active,j)){fog=true;continue;}
        const auto& t=w.tiles[j];
        if(t.pop)return "Too close / Cities must be at least 3 hexes apart.";
        if(d==1){
            if(t.terrain==6)port=true;
            if(t.openLand()||(t.terrain==6&&t.owner<0))++open;
        }
    }
    std::string hint=site.owner<0?"Pay 12 cr or 10 culture":"Found city for 1 order";
    hint+=" / "+std::to_string(open)+(open==1?" open hex":" open hexes");
    if(port)hint+=" / Port site";
    if(fog)hint+=" / Check fog";
    return hint;
}
