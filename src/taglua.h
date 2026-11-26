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


#ifndef LIBTAGLUA_H
#define LIBTAGLUA_H


#ifdef __cplusplus
extern "C" {
#endif

#include <tagbase.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

int taglua_setup(lua_State *L, tag_db_t *db);
int luaopen_taglualib (lua_State *L);

#ifdef __cplusplus
}
#endif


#endif
