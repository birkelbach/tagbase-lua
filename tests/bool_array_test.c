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

    db = new_tagbase();
    L = luaL_newstate();
    luaL_openlibs(L);

    result = taglua_setup(L, db);
    xassert(result == 0);

    _execute_line(L, "x = add_tag('dummy', BOOL, 3)");
    _execute_line(L, "a = get_tag('dummy[0]', 1)");
    _execute_line(L, "b = get_tag('dummy[1]', 1)");
    _execute_line(L, "c = get_tag('dummy[2]', 1)");

    uint8_t data;
    tag_handle_t *h;
    h = tag_gethandle(db, "dummy", 3, NULL);

    _execute_line(L, "x:write({true, false, true})");
    tag_read_handle(db, h, &data);
    xassert(data == 0x05);

    _execute_line(L, "x:write({false, true, false})");
    tag_read_handle(db, h, &data);
    xassert(data == 0x02);

    _execute_line(L, "x:write({true, false, false})");
    tag_read_handle(db, h, &data);
    xassert(data == 0x01);

    tag_freehandle(h);
    h = tag_gethandle(db, "dummy[1]", 1, NULL);

    _execute_line(L, "x:write({true, false, false})");
    tag_read_handle(db, h, &data);
    xassert(data == 0x00);

    _execute_line(L, "x:write({false, true, false})");
    tag_read_handle(db, h, &data);
    xassert(data == 0x01);

    _execute_line(L, "test = a:read()");
    _execute_line(L, "assert(test == false)");
    _execute_line(L, "test = b:read()");
    _execute_line(L, "assert(test == true)");
    _execute_line(L, "test = c:read()");
    _execute_line(L, "assert(test == false)");

    exit(0);
}
