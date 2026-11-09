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
    type_int test;


    db = new_tagbase();

    L = luaL_newstate();

    result = taglua_setup(L, db);
    xassert(result == 0);

    line = "x = add_tag('dummy', 'int', 1)";
    luaL_loadstring(L, line);
    result = lua_pcall(L, 0, 0, 0);
    if(result) {
        TP("Error: %s", lua_tostring(L, -1));
    }
    xassert(result == 0);

    line = "x:write(14)";
    luaL_loadstring(L, line);
    result = lua_pcall(L, 0, 0, 0);
    if(result) {
        TP("Error: %s", lua_tostring(L, -1));
    }
    xassert(result == 0);

    tag_read(db, "dummy", 1, &test);
    xassert(test = 14);

    exit(0);
}
