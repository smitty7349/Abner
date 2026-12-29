static void supplyTests(){
    // Research unlocks a project, not its yield. New city buildings stack with
    // the earlier options, take worker assistance and shut down during repairs.
    {
        auto w=opening();
        auto& city=w.tiles[home];auto& civ=w.civ[0];
        civ.tech=(1<<Writing)|(1<<Tools)|(1<<Steel)|(1<<Electricity);
        civ.money=600;
        city.built=(1<<Mill)|(1<<Market)|(1<<Grid);
        const auto base=output(w,home);
        blocked(w,Build,home,Bank);blocked(w,Build,home,Factory);
        civ.tech|=1<<Banking;
        assert(enqueue(w,home,Bank).empty()&&!enqueue(w,home,Factory).empty());
        civ.tech|=1<<Engines;
        assert(enqueue(w,home,Factory).empty()&&validProduction(w));
        assert(output(w,home).money==base.money&&output(w,home).work==base.work);
        for(int project:{Bank,Factory}){
            assert(city.project==project&&!enqueue(w,home,project).empty());
            order(w,Assist,home,home);
            assert(city.works==3);
            order(w,Rush,home);
            assert(city.has(project)&&!queueCheck(w,home,project).empty());
            assert(output(w,home).money==base.money+8);
            assert(output(w,home).work==base.work+(project==Factory?7:0));
        }
        city.damage=1;
        auto down=output(w,home);
        city.built=0;
        assert(output(w,home).money==down.money&&output(w,home).work==down.work);
    }

    // A strong producer and a disaster-struck neighbor on an otherwise empty
    // plain. A road over an existing improvement counts toward the same route.
    auto w=opening();
    constexpr int dest=home+3,third=home+6;
    for(auto& t:w.tiles)if(t.owner==0)t={};
    auto& src=w.tiles[home];auto& dst=w.tiles[dest];
    dst={};src.owner=dst.owner=0;src.pop=2;dst.pop=3;
    src.built=(1<<Farm)|(1<<Factory);
    w.civ[0].tech=(1<<Tools)|(1<<Steel)|(1<<Engines);
    dst.terrain=3;dst.disaster=2;dst.project=Fort;
    for(int i:{home+1,home+2}){
        auto& field=w.tiles[i];
        field={};field.owner=0;field.terrain=3;field.improvement=Road;
    }
    auto& bridge=w.tiles[home+1];
    bridge.improvement=Crops;bridge.district=home;
    const auto left=output(w,home),right=output(w,dest),total=income(w,0);
    assert(connected(w,home,dest)&&right.food==-3&&right.work==1&&left.work==10);
    bridge.paved=true;
    auto donor=output(w,home),relief=output(w,dest);
    assert(donor.food==left.food-3&&donor.food>=2&&relief.food==0);
    assert(donor.work==left.work-3&&relief.work==right.work+3);
    assert(income(w,0).food==total.food&&income(w,0).work==total.work);
    auto next=w;
    advance(next);
    assert(next.tiles[dest].food==0&&next.tiles[dest].pop==3);
    assert(next.tiles[dest].works==relief.work&&next.tiles[home].food==donor.food);
    // A busy donor can spare two work when 15 remain. At 20 it needs all ten
    // to protect its two-turn completion date.
    src.project=Fort;src.works=workCost(w,Fort)-15;
    assert(output(w,home).work==8&&output(w,dest).work==3);
    src.works-=5;
    assert(output(w,home).work==10&&output(w,dest).work==1);
    src.project=Idle;src.works=0;
    for(int owner:{-1,1}){
        auto gap=w;gap.tiles[home+2].owner=owner;
        assert(output(gap,dest).food==right.food&&output(gap,dest).work==right.work);
    }
    auto ports=w;
    ports.civ[0].tech|=1<<Sailing;
    ports.tiles[home].built|=1<<Harbor;ports.tiles[dest].built|=1<<Harbor;
    ports.tiles[home+2]={};ports.tiles[home+2].terrain=6;
    assert(connected(ports,home,dest)&&output(ports,dest).work==right.work);
    bridge.paved=false;
    assert(output(w,dest).food==right.food&&output(w,dest).work==right.work);
    bridge.paved=true;
    dst.damage=1;
    assert(output(w,home).work==left.work);
    dst.damage=0;dst.works=workCost(w,Fort)-1;
    assert(output(w,home).work==left.work);
    dst.works=0;

    // The third city shares the same donor's budget, even across a junction
    // in the second city. Disable the first project to force an onward transfer.
    for(int i:{dest+1,dest+2})w.tiles[i]=w.tiles[home+2];
    w.tiles[third]=dst;
    auto a=output(w,home),b=output(w,dest),c=output(w,third);
    assert(roadPlan(w,0)[third].partners==2);
    assert(a.food==donor.food&&b.food+c.food==right.food*2+3);
    assert(a.work==donor.work&&b.work+c.work==right.work*2+3);
    assert(b.food>right.food&&c.food>right.food&&b.work>right.work&&c.work>right.work);
    dst.damage=1;
    assert(output(w,third).work==relief.work);
}
