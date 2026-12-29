{
        const int originalSize=mapSize;
        page=Setup;panel=None;mapSize=2;render();click({351,211});
        expect(mapSize==3&&widths[mapSize]==72&&heights[mapSize]==45,"Grand selectable from campaign setup");
        render();click({351,211});
        expect(mapSize==4&&widths[mapSize]==96&&heights[mapSize]==61,"Epic selectable from campaign setup");
        photo(L"epic.png");
        render();click({351,211});
        expect(!mapSize,"World size selector cycles back to Classic");
        start(w,11377,0,2,2,false,1,4);enter();
        const int west=w.index(0,30),east=w.index(-1,30);
        for(int i:{west,east}){
            auto& t=w.tiles[i];t={};t.owner=0;t.district=w.home(0);t.improvement=Road;
        }
        w.tiles[west].army=2;
        sight(w);focus(west);
        auto eastPoint=center(cam,east),nearby=center(cam,west);
        expect(cam.period==96&&eastPoint.x<nearby.x&&nearby.x-eastPoint.x<2*cam.r&&pick(cam,eastPoint.x,eastPoint.y)==east,"Seam neighbors draw and select side by side");
        for(int i=0;i<13;++i)key(VK_LEFT);
        for(int i=0;i<13;++i)key(VK_RIGHT);
        zoom(1.7f,eastPoint);
        expect(pick(cam,eastPoint.x,eastPoint.y)==east,"Wrapping pan and cursor zoom preserve the chosen hex");
        zoom(1/1.7f,eastPoint);mouse=eastPoint;photo(L"crossing.png");
        click(eastPoint,true);
        expect(selection==east&&w.tiles[east].army==2&&transit.path.size()==2,"Right-click crosses the date line in one step");
        key('M');expect(overview&&!cam.period&&cam.r<7,"Epic fits on the atlas in one copy");
        click(center(cam,east));
        expect(!overview&&selection==east&&cam.period==w.cols,"Zoom from Epic atlas to the east edge");
        key(VK_F5);key(VK_F9);
        expect(w.wraps()&&w.cols==96&&w.tiles[east].army==2,"Archive reload retains the far-edge deployment");
        for(auto& branch:buildingLines)for(int p:branch)
            if(benefitsArt::forProject(p).first==benefitsArt::Blank)throw std::runtime_error("Missing building icon");
        expect(benefitsArt::forProject(Bank).first==benefitsArt::Coin&&benefitsArt::forProject(School).first==benefitsArt::Flask&&
            benefitsArt::forProject(Temple).first==benefitsArt::Portico,"Building cards distinguish credits, science and culture");
        start(w,51703,0,2,2,false,1);enter();
        const int origin=w.home(0),campHex=origin+1;
        auto& civilians=w.tiles[campHex];civilians={};civilians.camp=1;civilians.workers=1;civilians.settlers=1;
        sight(w);focus(origin);engage(campHex);
        expect(panel==Conflict&&!w.links[0][1].war,"Capturing foreign civilians previews war before moving");
        message.clear();mouse={-100,-100};photo(L"capture.png");
        key(VK_ESCAPE);expect(!w.links[0][1].war&&civilians.camp==1,"Cancel leaves the civilians and peace intact");
        engage(campHex);render();click({366,451});
        expect(w.links[0][1].war&&civilians.side()==0&&civilians.workers&&civilians.settlers&&!buildsLeft(civilians),
               "Unopposed capture declares war and exhausts civilian actions");
        int otherField=campHex+1;
        w.tiles[otherField]={};w.tiles[otherField].camp=1;w.tiles[otherField].workers=2;
        sight(w);focus(origin-1);engage(otherField);
        expect(panel==None&&w.tiles[otherField].side()==0&&w.tiles[otherField].workers==2,"At war a field capture needs no second decision");
        start(w,51703,0,2,2,false,1);enter();render();
        click({1178,852});expect(panel==ReviewMoves&&w.active==0,"Review opens pending orders without ending the turn");
        key(VK_ESCAPE);render();click({1336,852});
        expect(page==Pass&&panel==None&&w.active==1&&w.round==1,"End turn hands off once even with unused moves");
        mapSize=originalSize;
    }
