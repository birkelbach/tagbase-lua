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

    _execute_line(L, "x = add_tag('dummy', INT, 3)");
    _execute_line(L, "a = get_tag('dummy[0]', 1)");
    _execute_line(L, "b = get_tag('dummy[1]', 1)");
    _execute_line(L, "c = get_tag('dummy[2]', 1)");

    type_int data[3];
    tag_handle_t *h;
    h = tag_gethandle(db, "dummy", 3, NULL);

    _execute_line(L, "x:write({111, 222, 333})");
    tag_read_handle(db, h, &data);
    xassert(data[0] == 111);
    xassert(data[1] == 222);
    xassert(data[2] == 333);

    _execute_line(L, "x:write({444, 555, 666})");
    tag_read_handle(db, h, &data);
    xassert(data[0] == 444);
    xassert(data[1] == 555);
    xassert(data[2] == 666);

    _execute_line(L, "test = a:read()");
    _execute_line(L, "print(test)");
    _execute_line(L, "assert(test == 444)");

    _execute_line(L, "test = b:read()");
    _execute_line(L, "print(test)");
    _execute_line(L, "assert(test == 555)");

    _execute_line(L, "test = c:read()");
    _execute_line(L, "print(test)");
    _execute_line(L, "assert(test == 666)");

    exit(0);
}
