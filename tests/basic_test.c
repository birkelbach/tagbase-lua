#include <lauxlib.h>
#include <stdlib.h>
#include <taglua.h>
#include <tagbase.h>
#include "testing.h"


int
main(int argc, char *argv[]) {
    tag_db_t *db;
    lua_State *L;
    int result;
    char *line;


    db = new_tagbase();

    L = luaL_newstate();

    result = taglua_setup(L, db);
    xassert(result == 0);

    line = "add_tag('dummy', 'int', 1)";
    luaL_loadstring(L, line);
    result = lua_pcall(L, 0, 0, 0);
    if(result) {
        TP("Error: %s", lua_tostring(L, -1));
    }
    xassert(result == 0);

    exit(0);
}