// The map remains interactive while inspecting supply links.
bool App::logisticsVisible()const{
    return logistics&&!menu&&!game.practice&&!school.active()&&!paused&&!help&&game.winner<0&&
        !options&&!profile.open&&!crewPanel&&!regiments&&!worksOpen&&!combined&&!spacePanel.open&&
        !passengers.open()&&!directives.open&&!diplomacy.open&&!strategy.panel&&!strategy.custom()&&
        !build&&!planner.open()&&!aimingNuke()&&!aimingSatellite()&&
        !relocating&&!showArmy&&!sharing.open&&!browsing&&!conditions&&!confirm;
}
void App::logisticsAction(int id){
    if(menu||paused||game.winner>=0)return;
    if(id==7200){
        if(game.practice||school.active()){notify("Field logistics is available in live battles.");return;}
        if(build||planner.open()||aimingSatellite()||aimingNuke()||relocating){
            notify("Finish placement before opening field logistics.");return;
        }
        logistics=!logistics;buttons.clear();return;
    }
    if(!logisticsVisible())return;
    message=game.field.order(game,selected.size()==1?first():nullptr,id);
    notice=4;
}
