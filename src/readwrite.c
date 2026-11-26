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


#include <lauxlib.h>
#include <lua.h>
#include <stdlib.h>
#include <common.h>
#include <tagbase.h>

/* This is just a convenience since I needs to pass multiple pieces
 * of data back from the cdt_iter callback. */
struct iter_udata {
    lua_State *L;
    tag_db_t *db;
    void *data;
    void *mask;
    int error;
};


/* This function figures out what type of data the tag is and translates
 * buff appropriately and pushes the value onto the lua stack */
static inline void
_read_to_stack(lua_State *L, tag_type type, void *buff) {
    switch (type) {
        /* Each number has to be cast to the right datatype then dereferenced
           and then cast to double for pushing into the Lua stack */
        case TYPE_BYTE:
            lua_pushinteger(L, (lua_Integer)*((type_byte *)buff));
            break;
        case TYPE_SINT:
        case TYPE_CHAR:
            lua_pushinteger(L, (lua_Integer)*((type_sint *)buff));
            break;
        case TYPE_WORD:
        case TYPE_UINT:
            lua_pushinteger(L, (lua_Integer)*((type_uint *)buff));
            break;
        case TYPE_INT:
            lua_pushinteger(L, (lua_Integer)*((type_int *)buff));
            break;
        case TYPE_DWORD:
        case TYPE_UDINT:
            lua_pushinteger(L, (lua_Integer)*((type_udint *)buff));
            break;
        case TYPE_DINT:
            lua_pushinteger(L, (lua_Integer)*((type_dint *)buff));
            break;
        case TYPE_REAL:
            lua_pushnumber(L, *((type_real *)buff));
            break;
        case TYPE_LWORD:
        case TYPE_ULINT:
            lua_pushnumber(L, (lua_Integer)*((type_ulint *)buff));
            break;
        case TYPE_TIME:
        case TYPE_LINT:
            lua_pushinteger(L, (lua_Integer)*((type_lint *)buff));
            break;
        case TYPE_LREAL:
            lua_pushnumber(L, *((type_lreal *)buff));
            break;
    }
}


/* Takes the Lua value at the top of the stack, converts it and places it
 * in the proper place in data.  The mask is set as well.  */
static inline void
_write_from_stack(lua_State *L, unsigned int type, void *data, void *mask, int index) {
    lua_Integer x;

    switch (type) {
        case TYPE_BYTE:
            x = lua_tointeger(L, -1) % 256;
            ((type_byte *)data)[index] = x;
            ((type_byte *)mask)[index] = 0xFF;
            break;
        case TYPE_SINT:
        case TYPE_CHAR:
            x = lua_tointeger(L, -1) % 256;
            ((type_sint *)data)[index] = x;
            ((type_sint *)mask)[index] = -1; //0xFF;
            break;
        case TYPE_WORD:
        case TYPE_UINT:
            ((type_uint *)data)[index] = lua_tonumber(L, -1);
            ((type_uint *)mask)[index] = 0xFFFF;
            break;
        case TYPE_INT:
            ((type_int *)data)[index] = lua_tonumber(L, -1);
            ((type_int *)mask)[index] = -1; //0xFFFF;
            break;
        case TYPE_DWORD:
        case TYPE_UDINT:
        case TYPE_TIME:
            ((type_udint *)data)[index] = lua_tonumber(L, -1);
            ((type_udint *)mask)[index] = 0xFFFFFFFF;
            break;
        case TYPE_DINT:
            ((type_dint *)data)[index] = lua_tonumber(L, -1);
            ((type_dint *)mask)[index] = 0xFFFFFFFF;
            break;
        case TYPE_REAL:
            ((type_real *)data)[index] = (type_real)lua_tonumber(L, -1);
            ((uint32_t *)mask)[index] = 0xFFFFFFFF;
            break;
        case TYPE_LWORD:
        case TYPE_ULINT:
            ((type_ulint *)data)[index] = lua_tonumber(L, -1);
            ((type_ulint *)mask)[index] = TYPE_64_ONES;
            break;
        case TYPE_LINT:
            ((type_lint *)data)[index] = lua_tonumber(L, -1);
            ((type_lint *)mask)[index] = TYPE_64_ONES;
            break;
        case TYPE_LREAL:
            ((type_lreal *)data)[index] = lua_tonumber(L, -1);
            ((uint64_t *)mask)[index] = TYPE_64_ONES;
            break;
    }
}

static void
_push_string(lua_State *L, cdt_iter_t tag, void *data) {
    char s[tag.count+1];

    memcpy(s, data, tag.count);
    s[tag.count] = '\0';
    lua_pushstring(L, s);
}


/* This function reads the variable from the top of the Lua stack
   and sends it to the opendax tag given by *tagname */
int
_pop_base_datatype(lua_State *L, cdt_iter_t tag, void *data, void *mask) {
    int n, bit;
    size_t len;
    const char *s;

    if(tag.count > 1) { /* The tag is an array */
        if(lua_type(L, -1) == LUA_TSTRING) {
            s = lua_tolstring(L, -1, &len);
            memcpy(data, s, tag.count<len ? tag.count : len);
            memset(mask, 0xFF, tag.count); /* Change it all */
        } else {
            /* Check that the second parameter is a table */
            if( ! lua_istable(L, -1) ) {
                lua_pushfstring(L, "Table needed to set tag");
                return -1;
            }
            /* We're just searching for indexes in the table.  Anything
             * other than numerical indexes in the table don't count */
            for(n = 0; n < tag.count; n++) {
                lua_rawgeti(L, -1, n + 1);
                if(! lua_isnil(L, -1)) {
                    if(tag.type == TYPE_BOOL) {
                        /* Handle the boolean */
                        bit = n + tag.bit;
                        if(lua_toboolean(L, -1)) {
                            ((uint8_t *)data)[bit/8] |= (1 << (bit % 8));
                        } else {  /* If the bit in the buffer is not set */
                            ((uint8_t *)data)[bit/8] &= ~(1 << (bit % 8));
                        }
                        ((uint8_t *)mask)[bit/8] |= (1 << (bit % 8));
                    } else {
                        /* Handle the non-boolean */
                        _write_from_stack(L, tag.type, data, mask, n);
                    }
                }
                lua_pop(L, 1);
            }
        }
    } else { /* Retrieved tag is a single point */
        if(tag.type == TYPE_BOOL) {
            bit = tag.bit;
            if(lua_toboolean(L, -1)) {
                ((uint8_t *)data)[bit/8] |= (1 << (bit % 8));
            } else {  /* If the bit in the buffer is not set */
                ((uint8_t *)data)[bit/8] &= ~(1 << (bit % 8));
            }
            ((uint8_t *)mask)[bit/8] |= (1 << (bit % 8));
        } else {
            _write_from_stack(L, tag.type, data, mask, 0);
        }
    }
    return 0;
}


/* When the dax_cdt_iter() function that refers to this function returns
 * there should be a table at the top of the stack that represents the
 * contents of the member given by 'member' */
static void
_push_base_datatype(lua_State *L, cdt_iter_t tag, void *data) {
    int n, bit;

    /* We have to treat Booleans differently */
    if(tag.type == TYPE_BOOL) {
        /* Check to see if it's an array */
        if(tag.count > 1 ) {
            lua_createtable(L, tag.count, 0);
            for(n = 0; n < tag.count ; n++) {
                bit = n + tag.bit;
                if(((uint8_t *)data)[bit/8] & (1 << (bit % 8))) { /* If *buff bit is set */
                    lua_pushboolean(L, 1);
                } else {  /* If the bit in the buffer is not set */
                    lua_pushboolean(L, 0);
                }
                lua_rawseti(L, -2, n + 1);
            }
        } else {
            if(((uint8_t *)data)[tag.bit/8] & (1 << (tag.bit % 8))) { /* If *buff bit is set */
                lua_pushboolean(L, 1);
            } else {  /* If the bit in the buffer is not set */
                lua_pushboolean(L, 0);
            }
        }
    } else { /* Not a boolean */
        /* Push the data up to the lua interpreter stack */
        if(tag.count > 1) { /* We need to return a table */
            if(tag.type == TYPE_CHAR) { /* Treat a CHAR array as a string */
                _push_string(L, tag, data);
            } else {
                lua_createtable(L, tag.count, 0);
                for(n = 0; n < tag.count ; n++) {
                    _read_to_stack(L, tag.type, (uint8_t *)data + (TYPESIZE(tag.type) / 8) * n);
                    lua_rawseti(L, -2, n + 1); /* Lua likes 1 indexed arrays */
                }
            }
        } else { /* It's a single value */
            _read_to_stack(L, tag.type, data);
        }
    }
}


static void
_read_callback(cdt_iter_t member, void *udata) {
    lua_State *L = ((struct iter_udata *)udata)->L;
    unsigned char *data = ((struct iter_udata *)udata)->data;
    tag_db_t *db = ((struct iter_udata *)udata)->db;
    int offset, n;
    struct iter_udata newdata;

    lua_pushstring(L, member.name);

    if(IS_CUSTOM(member.type)) {
        lua_newtable(L);
        newdata.L = L;
        newdata.mask = NULL;
        newdata.error = 0;

        if(member.count > 1) {
            for(n = 0;n < member.count; n++) {
                lua_newtable(L);
                offset = member.byte + (n * tag_type_size(db, member.type));
                newdata.data = data + offset;
                tag_cdt_iter(db, member.type, &newdata , _read_callback);
                lua_rawseti(L, -2, n + 1);
            }
        } else {
            newdata.data = data + member.byte;
            tag_cdt_iter(db, member.type, &newdata, _read_callback);
        }
    } else {
        _push_base_datatype(L, member, data + member.byte);
    }
    lua_rawset(L, -3);
}



/* This is the recursive callback function that is passed to
 * dax_cdt_iter() to handle the compound data types.  If the
 * type has nested cdt's then this function will call itself */
static void
_write_callback(cdt_iter_t member, void *udata) {
    struct iter_udata newdata;
    tag_db_t *db = ((struct iter_udata *)udata)->db;

    lua_State *L = ((struct iter_udata *)udata)->L;
    unsigned char *data = ((struct iter_udata *)udata)->data;
    unsigned char *mask = ((struct iter_udata *)udata)->mask;
    int offset, n, result = 0;

    if(IS_CUSTOM(member.type)) {
        newdata.L = L;
        newdata.error = 0;
        lua_pushstring(L, member.name);
        lua_rawget(L, -2);
        if(member.count > 1) {
            for(n = 0;n < member.count; n++) {
                offset = member.byte + (n * tag_type_size(db, member.type));
                newdata.data = (char *)data + offset;
                newdata.mask = (char *)mask + offset;
                if( ! lua_istable(L, -1) ) {
                    lua_pushfstring(L, "Table needed to set - %s", member.name);
                    ((struct iter_udata *)udata)->error = -1;
                    return;
                }
                lua_rawgeti(L, -1, n+1);
                if(! lua_isnil(L, -1)) {
                    if( ! lua_istable(L, -1) ) {
                        lua_pop(L, 1);
                        lua_pushfstring(L, "Table needed to set - %s", member.name);
                        ((struct iter_udata *)udata)->error = -1;
                        return;
                    }
                    tag_cdt_iter(db, member.type, &newdata , _write_callback);
                }
                lua_pop(L, 1);
                if(newdata.error) {
                    ((struct iter_udata *)udata)->error = newdata.error;
                    return;
                }
            }
        } else {
            newdata.data = (char *)data + member.byte;
            newdata.mask = (char *)mask + member.byte;
            if(! lua_isnil(L, -1)) {
                if( ! lua_istable(L, -1) ) {
                    lua_pushfstring(L, "Table needed to set - %s", member.name);
                    ((struct iter_udata *)udata)->error = -1;
                    return;
                }
                tag_cdt_iter(db, member.type, &newdata, _write_callback);
            }
            if(newdata.error) {
                ((struct iter_udata *)udata)->error = newdata.error;
                return;
            }
        }
        lua_pop(L, 1);
    } else {
        lua_pushstring(L, member.name);
        lua_rawget(L, -2);
        if(! lua_isnil(L, -1)) {
            result = _pop_base_datatype(L, member, data + member.byte, mask + member.byte);
        }
        lua_pop(L, 1);
    }
    if(result) {
        ((struct iter_udata *)udata)->error = result;
    }
}

/* This function takes a data buffer as returned from the tag server and
 * converts it into the proper Lua value and pushes that onto the Lua stack */
/* This is the top level function for taking the data that is is in *data,
 * iterating through the tag give by handle 'h' and storing that information
 * into a Lua variable on the top of the Lua stack. */
void
taglua_tag_to_lua(lua_State *L, tag_db_t *db, tag_handle_t *h, void *data) {
    cdt_iter_t tag;
    struct iter_udata udata;
    int offset, n;

    udata.L = L;
    udata.db = db;
    udata.data = data;
    udata.mask = NULL;
    udata.error = 0;

    if(IS_CUSTOM(tag_handle_type(h))) {
        lua_newtable(L);

        if(tag_handle_count(h) > 1) {
            for(n = 0; n < tag_handle_count(h); n++) {
                lua_newtable(L);
                offset = n * tag_type_size(db, tag_handle_type(h));
                udata.data = (char *)data + offset;
                tag_cdt_iter(db, tag_handle_type(h), &udata, _read_callback);
                lua_rawseti(L, -2, n+1);
            }
        } else {
            tag_cdt_iter(db, tag_handle_type(h), &udata, _read_callback);
        }
    } else {
        tag.count = tag_handle_count(h);
        tag.type = tag_handle_type(h);
        tag.byte = 0;
        tag.bit = 0;
        _push_base_datatype(L, tag, data);
    }
}


/* Main function that takes the tag on the top of the given Lua stack
 * and converts it to a *data area and a *mask area that can be written
 * to the tag server.  data and mask should be allocated and be large
 * enough to hold the entire tag. */
/* This function takes care of the top level of the tag.  If the tag
 * is a simple base datatype tag then the _pop_base_datatype() function
 * is called directly and write is complete.  If the tag is a compound
 * datatype then the top level is taken care of and then it's turned
 * over to the recursive write_callback() function through the
 * cdt iterator. */
int
taglua_lua_to_tag(lua_State *L, tag_db_t *db, tag_handle_t *h, void* data, void *mask) {
    cdt_iter_t tag;
    struct iter_udata udata;
    int n, offset;

    if(IS_CUSTOM(tag_handle_type(h))) {
        udata.L = L;
        udata.error = 0;
        if(tag_handle_count(h) > 1) {
            for(n = 0; n < tag_handle_count(h); n++) {
                offset = n * tag_type_size(db, tag_handle_type(h));
                udata.data = (char *)data + offset;
                udata.mask = (char *)mask + offset;
                if( ! lua_istable(L, -1) ) {
                    lua_pushfstring(L, "Table needed to set Tag");
                    return -1;
                }
                lua_rawgeti(L, -1, n+1);
                if(! lua_isnil(L, -1)) {
                    if( ! lua_istable(L, -1) ) {
                        lua_pop(L, 1);
                        lua_pushstring(L, "Table needed to set tag");
                        return -1;
                    }
                    tag_cdt_iter(db, tag_handle_type(h), &udata , _write_callback);
                }
                lua_pop(L, 1);
                if(udata.error) {
                    return udata.error;
                }
            }
        } else { /* Only one CDT */
            udata.data = data;
            udata.mask = mask;
            if(! lua_isnil(L, -1)) {
                if( ! lua_istable(L, -1) ) {
                    lua_pushstring(L, "Table needed to set Tag");
                    return -1;
                }
                tag_cdt_iter(db, tag_handle_type(h), &udata , _write_callback);
            }
            if(udata.error) {
                return udata.error;
            }
        }
    } else { /* Base data type */
        tag.count = tag_handle_count(h);
        tag.type = tag_handle_type(h);
        tag.byte = 0;
        tag.bit = 0;
        return _pop_base_datatype(L, tag, data, mask);
    }
    return 0;
}

static void
_read_tag(lua_State *L, tag_db_t *db, tag_handle_t *h) {
    int result;
    void *data;

    if(h == NULL || db == NULL) {
        luaL_error(L, "Bad argument to tag_read()");
    }
    data = malloc(tag_handle_size(h));
    if(data == NULL) {
        luaL_error(L, "tag_read() unable to allocate data area");
    }

    result = tag_read_handle(db, h, data);

    if(result) {
        free(data);
        luaL_error(L, "dax_read_tag() returned %d", result);
    }
    /* This function figures all the tag data out and pushes the right
     * thing onto the top of the Lua stack */
    taglua_tag_to_lua(L, db, h, data);

    free(data);
}


int
read_tag(lua_State *L) {
    tag_wrap_t *tag_wrap;

    /* If we are called as tag:read() then the first argument should be a userdata tag wrapper */
    tag_wrap = luaL_checkudata(L, 1, "TagBase.tag");
    /* Remove the userdata so the caller has a clean stack with the rest of the arguments*/
    lua_remove(L, 1);
    _read_tag(L, tag_wrap->db, tag_wrap->h);
    return 1;
}

int db_read_tag(lua_State *L) {
    tag_db_t **db_ptr;
    tag_db_t *db;
    tag_wrap_t *tagw;
    tag_handle_t *h;
    char *tagname;
    int count;
    int err;

    if(lua_isuserdata(L, 1)) {
        db_ptr = luaL_checkudata(L, 1, "TagBase.db");
        db = *db_ptr;
        /* Remove the userdata so the caller has a clean stack with the rest of the arguments*/
        lua_remove(L, 1);
    }
    if(lua_gettop(L) < 1) {
        luaL_error(L, "Wrong number of arguments passed to tag_write()");
    }
    if(lua_isuserdata(L, 1)) {
        tagw = luaL_checkudata(L, 1, "TagBase.tag");
        lua_remove(L, 1);
        _read_tag(L, tagw->db, tagw->h);
    } else {
        tagname = (char *)lua_tostring(L, 1);
        if(lua_gettop(L) >= 3) {
            count  = lua_tointeger(L, 2);
            lua_remove(L, 1);
            lua_remove(L, 1);
        } else {
            count = 0;
            lua_remove(L, 1);
        }
        h = tag_gethandle(db, tagname, count, &err);
        if(h == NULL) {
            luaL_error(L, "Unable to get handle for tag %s, count %d", tagname, count);
        }
        _read_tag(L, db, h);
    }
    return 0;
}


/* Generic tag writing logic.  Regardless of how we get called
   this function handles taking the Lua object from the top of
   the stack and converts it to tagbase data and writes it to
   the tag database */
static void
_write_tag(lua_State *L, tag_db_t *db, tag_handle_t *h) {
    void *data, *mask;
    int result, n;
    char q = 0;

    if(h == NULL || db == NULL) {
        luaL_error(L, "Bad argument to tag_write()");
    }
    data = malloc(tag_handle_size(h));
    if(data == NULL) {
        luaL_error(L, "tag_write() unable to allocate data area");
    }

    mask = malloc(tag_handle_size(h));
    if(mask == NULL) {
        free(data);
        luaL_error(L, "tag_write() unable to allocate mask memory");
    }
    bzero(mask, tag_handle_size(h));

    result = taglua_lua_to_tag(L, db, h, data, mask);
    if(result) {
        free(data);
        free(mask);
        lua_error(L); /* The error message should already be on top of the stack */
    }

    /* This checks the mask to determine which function to use
     * to write the data to the server */
    for(n = 0; n < tag_handle_size(h) && q == 0; n++) {
        if( ((unsigned char *)mask)[n] != 0xFF) {
            q = 1;
        }
    }
    if(q) {
        result = tag_mask_write_handle(db, h, data, mask);
    } else {
        result = tag_write_handle(db, h, data);
    }

    if(result) {
        free(data);
        free(mask);
        luaL_error(L, "dax_write/mask_tag() returned %d", result);
    }

    free(data);
    free(mask);
}

/* This is called from a tag object, so a tag wrapper object should
   be the first argument */
int
write_tag(lua_State *L) {
    tag_wrap_t *tag_wrap;

    /* If we are called as tag:write(data) then the first argument should be a userdata tag wrapper */
    tag_wrap = luaL_checkudata(L, 1, "TagBase.tag");
    /* Remove the userdata so clean up the stack */
    lua_remove(L, 1);

    if(lua_gettop(L) != 1) {
        luaL_error(L, "Wrong number of arguments passed to tag_write()");
    }

    _write_tag(L, tag_wrap->db, tag_wrap->h);

    return 0;
}

/* This should called with the db as the first argument */
int
db_write_tag(lua_State *L) {
    tag_db_t **db_ptr;
    tag_db_t *db;
    tag_wrap_t *tagw;
    tag_handle_t *h;
    char *tagname;
    int count;
    int err;

    if(lua_isuserdata(L, 1)) {
        db_ptr = luaL_checkudata(L, 1, "TagBase.db");
        db = *db_ptr;
        /* Remove the userdata so the caller has a clean stack with the rest of the arguments*/
        lua_remove(L, 1);
    }
    if(lua_gettop(L) < 2) {
        luaL_error(L, "Wrong number of arguments passed to tag_write()");
    }
    if(lua_isuserdata(L, 1)) {
        tagw = luaL_checkudata(L, 1, "TagBase.tag");
        lua_remove(L, 1);
        _write_tag(L, tagw->db, tagw->h);
    } else {
        tagname = (char *)lua_tostring(L, 1);
        if(lua_gettop(L) >= 3) {
            count  = lua_tointeger(L, 2);
            lua_remove(L, 1);
            lua_remove(L, 1);
        } else {
            count = 0;
            lua_remove(L, 1);
        }
        h = tag_gethandle(db, tagname, count, &err);
        if(h == NULL) {
            luaL_error(L, "Unable to get handle for tag %s, count %d", tagname, count);
        }
        _write_tag(L, db, h);
    }
    return 0;
}
