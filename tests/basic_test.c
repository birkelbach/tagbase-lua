#include <lauxlib.h>
#include <stdlib.h>
#include <taglua.h>
#include <tagbase.h>
#include "testing.h"

void
_execute_line(lua_State *L, char *line) {
    int result;
    luaL_loadstring(L, line);
    result = lua_pcall(L, 0, 0, 0);
    if(result) {
        TP("Error: %s", lua_tostring(L, -1));
    }
    xassert(result == 0);
}


int
main(int argc, char *argv[]) {
    tag_db_t *db;
    lua_State *L;
    int result;
    type_int test;

    db = new_tagbase();
    L = luaL_newstate();

    result = taglua_setup(L, db);
    xassert(result == 0);

    _execute_line(L, "x = add_tag('dummy', 'int', 1)");
    _execute_line(L, "y = add_tag('dopey', 'int', 1)");
    _execute_line(L, "test = x:write(14)");
    _execute_line(L, "y:write(test)");

    tag_read(db, "dopey", 1, &test);
    xassert(test = 14);

    exit(0);
}
