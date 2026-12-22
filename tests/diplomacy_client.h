{
    auto savedProfiles=profiles;
    action(Start);
    bool diplomacyBot=game.bots[1];game.bots[1]=true;
    game.team[0].metal=500;
    float bank=game.team[1].metal;
    int before=game.ticks;
    action(DiplomacyOpen);
    ensure(diplomacy.open&&!game.hasDiplomacy());
    advance(.1f);ensure(game.ticks==before);
    draw();click(DiplomacySide+1);
    key('1');ensure(game.ceasefire(0,1));
    draw();click(DiplomacyProposal+1);
    ensure(game.team[0].metal==400&&game.team[1].metal==bank+100);
    record="build/diplomacy.bmp";draw();key(VK_ESCAPE);
    ensure(!diplomacy.open&&game.ticks==before);
    draw();click(DiplomacyOpen);ensure(diplomacy.open);
    draw();click(DiplomacyClose);ensure(!diplomacy.open);
    game.bots[1]=diplomacyBot;
    action(Reset);profiles=savedProfiles;reset(game.mode);
    ensure(!game.hasDiplomacy());
    log<<"Diplomacy panel, battle pause, agreement, transfer and resume passed\n";
}
