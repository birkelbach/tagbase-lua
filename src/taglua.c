/*  TagBase - An open source Tag Data Storage Library
 *  Copyright (c) 2026 Phil Birkelbach
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

/*
 * This is the main source file for libtaglua, which is a Lua wrapper
 * for the tagbase library.
 */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <common.h>
#include <taglua.h>


/*  Checks if we are being called by a database object by seeing
    if the first argument is userdata with the db pointer. Otherwise
    we'll assume that we are being called by a closure and our
    database object pointer should be the first upvalue. */
tag_db_t *
get_db_from_lua(lua_State *L) {
    tag_db_t **db_ptr;
    tag_db_t *db;

    if(lua_isuserdata(L, 1)) {
        db_ptr = luaL_checkudata(L, 1, "TagBase.db");
        db = *db_ptr;
        /* Remove the userdata so the caller has a clean stack with the rest of the arguments*/
        lua_remove(L, 1);
    } else {
        db = lua_touserdata(L, lua_upvalueindex(1));
    }
    if(db == NULL) {
        luaL_error(L, "Not able to find database");
    }
    return db;
}



int
add_tag(lua_State *L) {
    const char *str;
    const char *name;
    tag_db_t *db;
    uint32_t count = 1;
    int err;
    tag_type type;
    tag_t *tag;
    tag_wrap_t *tag_wrap;

    db = get_db_from_lua(L);

    name = lua_tostring(L, 1);
    if(lua_type(L, 2) == LUA_TSTRING) {
        str = lua_tostring(L, 2);
        type = tag_get_type(db, (char *)str);
    } else {
        type = lua_tointeger(L, 2);
    }
    if(lua_gettop(L) >= 3) {
        count = lua_tointeger(L, 3);
    }
    tag = tag_add(db, (char *)name, type, count, 0, &err);
    if(tag == NULL) {
        luaL_error(L, "Unable to add tag error = %d", err);
    }
    if(db != NULL) {
        tag_wrap = (tag_wrap_t *)lua_newuserdata(L, sizeof(tag_wrap_t *));
        err = luaL_getmetatable(L, "TagBase.tag");
        if(err == 0) luaL_error(L, "Cannot find metatable");
        lua_setmetatable(L, -2);
        tag_wrap->db = db;
        tag_wrap->h = tag_gethandle(db, (char *)name, 0, NULL);
    }
    return 1;
}


/* Wrapper for the two tag retrieving functions */
int
get_tag(lua_State *L) {
    tag_db_t *db;
    tag_wrap_t *tag_wrap;
    int err;
    char *name;
    int count;

    db = get_db_from_lua(L);

    name = (char *)lua_tostring(L, 1);
    if(lua_gettop(L) >= 2) {
        count = lua_tointeger(L, 2);
    } else {
        count = 0;
    }

    tag_wrap = (tag_wrap_t *)lua_newuserdata(L, sizeof(tag_wrap_t *));
    err = luaL_getmetatable(L, "TagBase.tag");
    if(err == 0) luaL_error(L, "Cannot find metatable");
    lua_setmetatable(L, -2);
    tag_wrap->db = db;
    tag_wrap->h = tag_gethandle(db, (char *)name, count, NULL);

    return 1;
}


static int
_tag_index(lua_State *L) {
    const char *key;

    key = lua_tostring(L, 2);

    if(strcmp(key, "read") == 0 ) {
        lua_pushcfunction(L, read_tag);
    } else if(strcmp(key, "write") == 0 ) {
        lua_pushcfunction(L, write_tag);
    } else {
        lua_pushnil(L);
    }
    return 1;
}


static int
_tag_tostring(lua_State *L) {
    tag_wrap_t *tag_wrap;

    tag_wrap = luaL_checkudata(L, 1, "TagBase.tag");
    lua_pushfstring(L, "%s", tag_handle_name(tag_wrap->h));
    return 1;
}

static int
_collect_tag(lua_State *L) {
    tag_wrap_t *tag_wrap;

    tag_wrap = luaL_checkudata(L, 1, "TagBase.tag");
    tag_freehandle(tag_wrap->h);
    return 0;
}

static int
_db_index(lua_State *L) {
    const char *key;

    key = lua_tostring(L, 2);

    if(strcmp(key, "add_tag") == 0 ) {
        lua_pushcfunction(L, add_tag);
    } else if(strcmp(key, "get_tag") == 0) {
        lua_pushcfunction(L, get_tag);
    } else  if(strcmp(key, "add_cdt") == 0 ) {
        lua_pushcfunction(L, add_cdt);
    } else  if(strcmp(key, "read_tag") == 0 ) {
        lua_pushcfunction(L, db_read_tag);
    } else  if(strcmp(key, "write_tag") == 0 ) {
        lua_pushcfunction(L, db_write_tag);
    } else {
        lua_pushnil(L);
    }
    return 1;
}


static int
_db_tostring(lua_State *L) {
    tag_db_t **db_ptr;

    db_ptr = luaL_checkudata(L, 1, "TagBase.db");
    lua_pushfstring(L, "TagBase.db: %p", *db_ptr);
    return 1;
}


const luaL_Reg tag_m [] = {
    {"__index", _tag_index},
    {"__tostring", _tag_tostring},
    {"__gc", _collect_tag},
    {NULL, NULL}
};


const luaL_Reg db_m [] = {
    {"__index", _db_index},
    {"__tostring", _db_tostring},
    {NULL, NULL}
};


static int
_new_database(lua_State *L) {
    tag_db_t *db;
    tag_db_t **db_ptr;
    db = new_tagbase();
    if(db != NULL) {
        db_ptr = (tag_db_t **)lua_newuserdata(L, sizeof(tag_db_t *));
        luaL_getmetatable(L, "TagBase.db");
        lua_setmetatable(L, -2);
        *db_ptr = db;
    }
    return 1;
}


/* This array defines the functions that can be exported to a Lua script */
static const struct luaL_Reg taglib[] = {
    {"new_database", _new_database},
    // {"free", _dax_free},
    // {"cdt_create", _cdt_create},
    // {"tag_add", _tag_add},
    // {"tag_get", _tag_get},
    // {"tag_handle", _tag_handle},
    // {"tag_read", _tag_read},
    // {"read", _tag_read},
    // {"tag_write", _tag_write},
    // {"write", _tag_write},
    // {"tag_del", _tag_del},
    // {"event_add", _event_add},
    // {"event_del", _event_del},
    // {"event_wait", _event_wait},
    // {"event_poll", _event_poll},
    // {"override_add", _override_add},
    // {"override_set", _override_set},
    // {"override_clr",_override_clr},
    // {"override_del",_override_del},
    {NULL, NULL}  /* sentinel */
};


static void
_set_constants(lua_State *L) {
    lua_pushinteger(L, TYPE_BOOL);
    lua_setglobal(L, "BOOL");
    lua_pushinteger(L, TYPE_BYTE);
    lua_setglobal(L, "BYTE");
    lua_pushinteger(L, TYPE_SINT);
    lua_setglobal(L, "SINT");
    lua_pushinteger(L, TYPE_CHAR);
    lua_setglobal(L, "CHAR");
    lua_pushinteger(L, TYPE_WORD);
    lua_setglobal(L, "WORD");
    lua_pushinteger(L, TYPE_INT);
    lua_setglobal(L, "INT");
    lua_pushinteger(L, TYPE_UINT);
    lua_setglobal(L, "UINT");
    lua_pushinteger(L, TYPE_DWORD);
    lua_setglobal(L, "DWORD");
    lua_pushinteger(L, TYPE_DINT);
    lua_setglobal(L, "DINT");
    lua_pushinteger(L, TYPE_UDINT);
    lua_setglobal(L, "UDINT");
    lua_pushinteger(L, TYPE_TIME);
    lua_setglobal(L, "TIME");
    lua_pushinteger(L, TYPE_REAL);
    lua_setglobal(L, "REAL");
    lua_pushinteger(L, TYPE_LWORD);
    lua_setglobal(L, "LWORD");
    lua_pushinteger(L, TYPE_LINT);
    lua_setglobal(L, "LINT");
    lua_pushinteger(L, TYPE_ULINT);
    lua_setglobal(L, "ULINT");
    lua_pushinteger(L, TYPE_LREAL);
    lua_setglobal(L, "LREAL");
}

/* This is used to setup the system for embedded applications
   that have already allocated a tagbase database.  It uses a
   c closure to wrap the database pointer */
int
taglua_setup(lua_State *L, tag_db_t *db) {
    lua_pushlightuserdata(L, db);
    lua_pushcclosure(L, add_tag, 1);
    lua_setglobal(L, "add_tag");

    lua_pushlightuserdata(L, db);
    lua_pushcclosure(L, get_tag, 1);
    lua_setglobal(L, "get_tag");

    lua_pushlightuserdata(L, db);
    lua_pushcclosure(L, add_cdt, 1);
    lua_setglobal(L, "cdt_create");

    luaL_newmetatable(L, "TagBase.tag");
    luaL_setfuncs(L, tag_m, 0);
    _set_constants(L);

    return 0;
}

/* This registers all of the functions that are defined in the above array
 * to the Lua script given by L.  It places them in a table  and
 * leaves this table on the top of the stack.  This is the function that you
 * would pass to the 'package.loadlib()' function in the Lua script.
 * C program modules should probably use daxlua_register_function(). */
int
luaopen_tag(lua_State *L) {
    luaL_newmetatable(L, "TagBase.db");
    luaL_setfuncs(L, db_m, 0);
    luaL_newmetatable(L, "TagBase.tag");
    luaL_setfuncs(L, tag_m, 0);
    _set_constants(L);
 //   _set_attr_constants(L);

    luaL_newlib(L, taglib);

    return 1;
}
