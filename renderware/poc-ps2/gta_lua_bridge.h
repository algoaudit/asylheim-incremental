#ifndef GTA_LUA_BRIDGE_H
#define GTA_LUA_BRIDGE_H

// Echte Spielfunktionen fuer scripts.lua (Live-Studio Scratch-Bloecke):
//   spiel_stand()      -> { geld, ruf, tag, missionen, bulli_tank, wetter }
//   spiel_geld(delta)  -> EUR aendern ([-500, +500], nie < 0)
//   spiel_ruf(delta)   -> Ruf aendern ([-25, +25], 0..100)
//   spiel_ton(id)      -> 8-Kanal-Mixer SFX (0/1/2/6/7)
static int luaSpielStand(lua_State *l) {
    lua_newtable(l);
    lua_pushinteger(l, (lua_Integer)geld);
    lua_setfield(l, -2, "geld");
    lua_pushinteger(l, (lua_Integer)ruf);
    lua_setfield(l, -2, "ruf");
    lua_pushinteger(l, (lua_Integer)dayNumber);
    lua_setfield(l, -2, "tag");
    lua_pushinteger(l, (lua_Integer)missionCount);
    lua_setfield(l, -2, "missionen");
    lua_pushinteger(l, (lua_Integer)(int)(bulliTank + 0.5f));
    lua_setfield(l, -2, "bulli_tank");
    lua_pushinteger(l, (lua_Integer)weatherState);
    lua_setfield(l, -2, "wetter");
    return 1;
}
static int luaSpielGeld(lua_State *l) {
    lua_Integer roh = luaL_optinteger(l, 1, 0);
    int delta = roh > 500 ? 500 : (roh < -500 ? -500 : (int)roh);
    if (delta > 0) {
        addGeld(delta);
    } else if (delta < 0) {
        int abzug = -delta;
        if (abzug > geld) abzug = geld;
        geld -= abzug;
    }
    printf("lua_bridge geld delta=%d geld=%d\n", delta, geld);
    fflush(stdout);
    lua_pushinteger(l, (lua_Integer)geld);
    return 1;
}
static int luaSpielRuf(lua_State *l) {
    lua_Integer roh = luaL_optinteger(l, 1, 0);
    int delta = roh > 25 ? 25 : (roh < -25 ? -25 : (int)roh);
    ruf = clampRufVal(ruf + delta);
    printf("lua_bridge ruf delta=%d ruf=%d\n", delta, ruf);
    fflush(stdout);
    lua_pushinteger(l, (lua_Integer)ruf);
    return 1;
}
static int luaSpielTon(lua_State *l) {
    int id = (int)luaL_optinteger(l, 1, 0);
    printf("lua_bridge ton id=%d\n", id);
    fflush(stdout);
    if (id == 0 || id == 1 || id == 2) audioTone(id);
    else if (id == 6 || id == 7) sfxPlay(id);
    return 0;
}
static void luaBridgeRegister(lua_State *l) {
    lua_pushcfunction(l, luaSpielStand);
    lua_setglobal(l, "spiel_stand");
    lua_pushcfunction(l, luaSpielGeld);
    lua_setglobal(l, "spiel_geld");
    lua_pushcfunction(l, luaSpielRuf);
    lua_setglobal(l, "spiel_ruf");
    lua_pushcfunction(l, luaSpielTon);
    lua_setglobal(l, "spiel_ton");
}

#endif
