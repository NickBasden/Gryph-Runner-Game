#include "room.h"
#include "game_engine.h"
#include "world_loader.h"
#include "player.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "graph.h"
/* ============================================================
 * Headers to avoid modify.h files 
 * ============================================================ */
static Status collect_treasure_at(GameEngine *eng, Room *room, int x, int y);
static Room *find_room_by_id(const Graph *graph, int room_id);
Status game_engine_use_portal(GameEngine *eng);
Status game_engine_total_treasures(const GameEngine *eng, int *count_out);
Status player_uncollect(Player *p, int treasure_id);
static void undo_clear(void);
static int undo_load(int *px, int *py, int *proom, int *tid, int *tx, int *ty, int *push_id, int *push_x, int *push_y);
static void undo_save(int px, int py, int proom, int tid, int tx, int ty,int push_id, int push_x, int push_y);
Status game_engine_get_charset(const GameEngine *eng,char *wall_out,char *floor_out,char *player_out,char *pushable_out,char *treasure_out, char *portal_out) ;

/* ============================================================
 * Creation & Destruction
 * ============================================================ */

/*
 * game_engine_create
 * ------------------
 * Build the entire game state by:
 *   1. Loading the world using the world loader
 *   2. Creating a connectivity graph of rooms
 *   3. Loading the rendering charset
 *   4. Creating and placing the player in the starting room
 *
 * Parameters:
 *   config_path:
 *     Path to the world configuration file (must not be NULL).
 *
 *   engine_out:
 *     On success, receives an owning pointer to a newly created GameEngine.
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if inputs are NULL
 *   WL_ERR_DATAGEN if world loading fails
 *   NO_MEMORY on allocation failure
 *
 * Postconditions:
 *   On success, caller owns the engine and must call game_engine_destroy().
 */
Status game_engine_create(const char *config_file_path, GameEngine **engine_out) {
    if (config_file_path == NULL || engine_out == NULL) {
        return INVALID_ARGUMENT;
     }
            *engine_out = NULL;

    GameEngine *engine = calloc(1, sizeof(GameEngine));
    if (engine == NULL) {
        return NO_MEMORY;
    }

    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset;

    Status status = loader_load_world(config_file_path, &graph, &first_room, &num_rooms, &charset);

    if (status != OK) {
         free(engine);
            return status;
    }
    if (first_room == NULL) {
        graph_destroy(graph);
        free(engine);
                return INTERNAL_ERROR;
    }

    int start_x = 0;
    int start_y = 0;
    if (room_get_start_position(first_room, &start_x, &start_y) != OK) {
        graph_destroy(graph);
        free(engine);
             return INTERNAL_ERROR;
    }

    Player *player = NULL;
    status = player_create(first_room->id, start_x, start_y, &player);
    if (status != OK) {
        graph_destroy(graph);
        free(engine);
             return status;
    }

    engine->graph = graph;
    engine->player = player;
    engine->charset = charset;
    engine->initial_room_id = first_room->id;
    engine->initial_player_x = start_x;
    engine->initial_player_y = start_y;
    engine->room_count = num_rooms;
    *engine_out = engine;

    return OK;
}
/*
 * game_engine_destroy
 * -------------------
 * Destroy the game engine and all owned state.
 *
 * This frees:
 *   • The player
 *   • The connectivity graph
 *   • All rooms owned by the graph
 */
void game_engine_destroy(GameEngine *eng) {
    if (eng == NULL) {
        return;
    }
    player_destroy(eng->player);
    graph_destroy(eng->graph);
    free(eng);
}

/* ============================================================
 * Player Access
 * ============================================================ */

/*
 * Retrieve the current player.
 *
 * The returned pointer is owned by the engine and remains valid
 * for the lifetime of the engine.
 *
 * Returns:
 *   Pointer to the player on success
 *   NULL if eng is NULL
 */
const Player *game_engine_get_player(const GameEngine *eng) {
    if (eng == NULL) {
        return NULL;
    }
    return eng->player;
}
/* ============================================================
 * Player Movement & Interaction
 * ============================================================ */

/*
 * Attempt to move the player in the given direction.
 *
 * Movement logic:
 *   • Walls block movement
 *   • Pushables may be pushed
 *   • Treasures may be collected
 *   • Portals trigger room transitions
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if inputs are invalid
 *   ROOM_IMPASSABLE if movement is blocked
 *   GE_NO_SUCH_ROOM if a referenced room does not exist
 *   INTERNAL_ERROR on invariant failure
 */
Status game_engine_move_player(GameEngine *eng, Direction dir) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (eng->graph == NULL || eng->player == NULL) {
        return INTERNAL_ERROR;
    }

    Room *cur = find_room_by_id(eng->graph, player_get_room(eng->player));
    if (cur == NULL) {
        return GE_NO_SUCH_ROOM;
    }

    int current_x = 0;
    int current_y = 0;
 
    if (player_get_position(eng->player, &current_x, &current_y) != OK) {
        return INTERNAL_ERROR;
    }
    int saved_px = current_x;
    int saved_py = current_y;
    int saved_proom = player_get_room(eng->player);
    int new_x = current_x;
    int new_y = current_y;
    if (dir == DIR_NORTH) {
        new_y -= 1;
    } else if (dir == DIR_SOUTH) {
        new_y += 1;
    } else if (dir == DIR_WEST) {
        new_x -= 1;
    } else if (dir == DIR_EAST) {
        new_x += 1;
    } else {
        return INVALID_ARGUMENT;
    }
    int tid = room_get_treasure_at(cur, new_x, new_y);

    if (tid >= 0) {
        undo_save(saved_px, saved_py, saved_proom, tid, new_x, new_y, -1, 0, 0);
        Status s = collect_treasure_at(eng, cur, new_x, new_y);

        if (s != OK) return s;
             return player_set_position(eng->player, new_x, new_y);
    }
    int tile_id = -1;
    RoomTileType tile = room_classify_tile(cur, new_x, new_y, &tile_id);

    if (tile == ROOM_TILE_INVALID || tile == ROOM_TILE_WALL) {
        collect_treasure_at(eng, cur, current_x, current_y);
            return ROOM_IMPASSABLE;
    }
    if (tile == ROOM_TILE_PORTAL && tile_id == -1) {
        return ROOM_IMPASSABLE;
    }
    if (tile == ROOM_TILE_PUSHABLE) {
        int old_push_x = cur->pushables[tile_id].x;
        int old_push_y = cur->pushables[tile_id].y;

        Status push_status = room_try_push(cur, tile_id, dir);
        if (push_status != OK) {
             return ROOM_IMPASSABLE;
        }
        undo_save(saved_px, saved_py, saved_proom, -1, 0, 0, tile_id, old_push_x, old_push_y);
    } else {
        undo_save(saved_px, saved_py, saved_proom, -1, 0, 0, -1, 0, 0);
    }

    if (player_set_position(eng->player, new_x, new_y) != OK) {
        return INTERNAL_ERROR;
    }

    return OK;
}
// Same idea as old logic but split it into to parts to classify is it was a tile and then another to move
//through it that way we can call this function when '>' is pressed
Status game_engine_use_portal(GameEngine *eng) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (eng->graph == NULL || eng->player == NULL) {
        return INTERNAL_ERROR;
    }

    Room *cur = find_room_by_id(eng->graph, player_get_room(eng->player));
    if (cur == NULL) {
        return GE_NO_SUCH_ROOM;
    }

    int x = 0;
    int y = 0;
    if (player_get_position(eng->player, &x, &y) != OK) {
        return INTERNAL_ERROR;
    }

    int dest_id = room_get_portal_destination(cur, x, y);
    if (dest_id == -1) {
        return ROOM_NO_PORTAL;
    }

    Room *dest = find_room_by_id(eng->graph, dest_id);
    if (dest == NULL) {
        return GE_NO_SUCH_ROOM;
    }
//start pos of dest room
    int sx = 0;
    int sy = 0;
    if (room_get_start_position(dest, &sx, &sy) != OK) {
        return INTERNAL_ERROR;
    }
    if (player_move_to_room(eng->player, dest_id) != OK ||
        player_set_position(eng->player, sx, sy) != OK) {
            return INTERNAL_ERROR;
    }

    return OK;
}

/* ============================================================
 * Metadata Queries
 * ============================================================ */

 /*
 * Retrieve the total number of rooms in the world.
 *
 * Returns:
 *   OK on success (count_out is set)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if count_out is NULL
 */
Status game_engine_get_room_count(const GameEngine *eng, int *count_out) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (count_out == NULL) {
        return NULL_POINTER;
    }
    *count_out = eng->room_count;
    return OK;
}
/*
 * Retrieve the width and height of the player's current room.
 *
 * Returns:
 *   OK on success (width_out and height_out are set)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if width_out or height_out are NULL
 *   INTERNAL_ERROR if player or room is invalid
 *   GE_NO_SUCH_ROOM if the current room cannot be found
 */
Status game_engine_get_room_dimensions(const GameEngine *eng,
                                       int *width_out,
                                       int *height_out) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (width_out == NULL || height_out == NULL) {
        return NULL_POINTER;
    }
    if (eng->graph == NULL || eng->player == NULL) {
        return INTERNAL_ERROR;
    }

    Room *cur = find_room_by_id(eng->graph, player_get_room(eng->player));
    if (cur == NULL) {
        return GE_NO_SUCH_ROOM;
    }

    *width_out = cur->width;
    *height_out = cur->height;
    return OK;
}
/* ============================================================
 * Resetting / Restarting
 * ============================================================ */

/*
 * Reset the game to its initial state.
 *
 *  
 * Effects:
 *   • Player returns to starting room and position
 *   • Collected treasures become available again (Player and Room are updated accordingly)
 *   • Pushables return to their initial positions
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if eng is NULL
 *   INTERNAL_ERROR if reset cannot complete (this covers all internal engine state errors)
 */
Status game_engine_reset(GameEngine *eng) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (eng->graph == NULL || eng->player == NULL) {
        return INTERNAL_ERROR;
    }

    const void * const *payloads = NULL;
    int count = 0;
    if (graph_get_all_payloads(eng->graph, &payloads, &count) != GRAPH_STATUS_OK) {
        return INTERNAL_ERROR;
    }

    for (int i = 0; i < count; i++) {
        Room *r = (Room *)payloads[i];
        if (r == NULL) {
            return INTERNAL_ERROR;
        }
        for (int j = 0; j < r->pushable_count; j++) {
            r->pushables[j].x = r->pushables[j].initial_x;
            r->pushables[j].y = r->pushables[j].initial_y;
        }
        for (int j = 0; j < r->treasure_count; j++) {
            r->treasures[j].collected = false;
            r->treasures[j].x = r->treasures[j].initial_x;
            r->treasures[j].y = r->treasures[j].initial_y;
        }
    }

    if (player_reset_to_start(eng->player,
                              eng->initial_room_id,
                              eng->initial_player_x,
                              eng->initial_player_y) != OK) {
        return INTERNAL_ERROR;
    }
    return OK;
}
/* ============================================================
 * Room Rendering
 * ============================================================ */

/*
 * Render the player's current room as a string.
 *
 * The output includes:
 *   • Walls and floor
 *   • Portals
 *   • Treasures
 *   • Pushables
 *   • Player character
 *
 * The output is formatted as a multi-line string with linefeeds after
 * each row, suitable for printing to the console.
 *
 * Parameters:
 *   eng:
 *     The game engine.
 *
 *   str_out:
 *     On success, receives a newly allocated string.
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if inputs are invalid
 *   INTERNAL_ERROR on rendering failure
 *
 * Ownership:
 *   The caller must free() the returned string.
 */
Status game_engine_render_current_room(const GameEngine *eng, char **str_out) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (str_out == NULL) {
        return NULL_POINTER;
    }
    if (eng->graph == NULL || eng->player == NULL) {
        return INTERNAL_ERROR;
    }

    Room *current_room = find_room_by_id(eng->graph, player_get_room(eng->player));
    if (current_room == NULL) {
        return GE_NO_SUCH_ROOM;
    }

    int w = current_room->width;
    int h = current_room->height;
    char *flat_buf = malloc((size_t)w * (size_t)h);
    if (flat_buf == NULL) {
        return NO_MEMORY;
    }

    Status status = room_render(current_room, &eng->charset, flat_buf, w, h);
    if (status != OK) {
        free(flat_buf);
        return INTERNAL_ERROR;
    }

    int player_x = 0;
    int player_y = 0;
    if (player_get_position(eng->player, &player_x, &player_y) != OK) {
        free(flat_buf);
        return INTERNAL_ERROR;
    }
    if (player_x >= 0 && player_x < w && player_y >= 0 && player_y < h) {
        flat_buf[player_y * w + player_x] = eng->charset.player;
    }

    char *buffer = malloc((long)(w + 1) * (long)h + 1);
    if (buffer == NULL) {
        free(flat_buf);
        return NO_MEMORY;
    }
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            buffer[row * (w + 1) + col] = flat_buf[row * w + col];
        }
        buffer[row * (w + 1) + w] = '\n';
    }
    buffer[(size_t)(w + 1) * (size_t)h] = '\0';

    free(flat_buf);
    *str_out = buffer;
    return OK;
}
/*
 * Retrieve all room IDs in the loaded world.
 *
 * Returns:
 *   OK on success (ids_out and count_out are set)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if ids_out or count_out are NULL
 *   INTERNAL_ERROR if graph is invalid
 *   NO_MEMORY on allocation failure
 *
 * Ownership:
 *   The caller owns the returned array and must free() it.
 */
Status game_engine_get_room_ids(const GameEngine *eng, int **ids_out, int *count_out) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (ids_out == NULL || count_out == NULL) {
        return NULL_POINTER;
    }
    if (eng->graph == NULL) {
        return INTERNAL_ERROR;
    }

    const void * const *payloads = NULL;
    if (graph_get_all_payloads(eng->graph, &payloads, count_out) != GRAPH_STATUS_OK) {
        return INTERNAL_ERROR;
    }

    *ids_out = malloc(sizeof(int) * (size_t)(*count_out));
    if (*ids_out == NULL && *count_out > 0) {
        return NO_MEMORY;
    }
    for (int i = 0; i < *count_out; i++) {
        Room *room = (Room *)payloads[i];
        if (room == NULL) {
            free(*ids_out);
            *ids_out = NULL;
            return INTERNAL_ERROR;
        }
        (*ids_out)[i] = room->id;
    }
    return OK;
}
/*
 * Render a room by ID into a newly allocated string (no player overlay).
 *
 * The output includes:
 *   - Walls and floor
 *   - Portals
 *   - Treasures
 *   - Pushables 
 *   - Does NOT include player character
 *
 * Returns:
 *   OK on success (str_out receives newly allocated string)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if str_out is NULL
 *   GE_NO_SUCH_ROOM if room_id is invalid
 *
 * Ownership:
 *   The caller must free() the returned string.
 */
Status game_engine_render_room(const GameEngine *eng, int room_id, char **str_out) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (str_out == NULL) {
        return NULL_POINTER;
    }
    if (eng->graph == NULL) {
        return INTERNAL_ERROR;
    }

    Room *target_room = find_room_by_id(eng->graph, room_id);
    if (target_room == NULL) {
        return GE_NO_SUCH_ROOM;
    }

    int w = target_room->width;
    int h = target_room->height;
    char *flat_buf = malloc((size_t)w * (size_t)h);
    if (flat_buf == NULL) {
        return NO_MEMORY;
    }
    if (room_render(target_room, &eng->charset, flat_buf, w, h) != OK) {
        free(flat_buf);
        return INTERNAL_ERROR;
    }

    char *final_str = malloc((long)(w + 1) * (long)h + 1);
    if (final_str == NULL) {
        free(flat_buf);
        return NO_MEMORY;
    }
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            final_str[row * (w + 1) + col] = flat_buf[row * w + col];
        }
        final_str[row * (w + 1) + w] = '\n';
    }
    final_str[(long)(w + 1) * (long)h] = '\0';

    *str_out = final_str;
    free(flat_buf);
    return OK;
}
/* **********************************************************
 * ********************** ADDED FOR A2 **********************
 * ********************************************************** */

/* ============================================================
 * Memory Utilities
 * ============================================================ */

/*
 * Free a heap buffer allocated by the game engine (e.g., render string).
 *
 * This is required for C/Python interoperability in A2 and A3
 *
 */
void game_engine_free_string(void *ptr) {
    free(ptr);
}

Status game_engine_collect_treasure_by_id(GameEngine *eng, int treasure_id) {
    if (eng == NULL) return INVALID_ARGUMENT;
    if (eng->graph == NULL || eng->player == NULL) return INTERNAL_ERROR;

    const void * const *payloads = NULL;
    int count = 0;
    if (graph_get_all_payloads(eng->graph, &payloads, &count) != GRAPH_STATUS_OK) {
        return INTERNAL_ERROR;
    }

    for (int i = 0; i < count; i++) {
        Room *room = (Room *)payloads[i];
        if (room == NULL) continue;
        for (int j = 0; j < room->treasure_count; j++) {
            if (room->treasures[j].id == treasure_id) {
                Treasure *treasure = NULL;
                Status s = room_pick_up_treasure(room, treasure_id, &treasure);
                if (s != OK) return s;
                treasure->collected = false;
                s = player_try_collect(eng->player, treasure);
                treasure->collected = true;
                return s;
            }
        }
    }
    return ROOM_NOT_FOUND;
}

/// helper functions from base code in A1 to decrease cong complexity
static Status collect_treasure_at(GameEngine *eng, Room *room, int x, int y) {
    int tid = room_get_treasure_at(room, x, y);
    if (tid < 0) {
        return ROOM_IMPASSABLE;
    }

    Treasure *treasure = NULL;
    if (room_pick_up_treasure(room, tid, &treasure) != OK || treasure == NULL) {
        return ROOM_IMPASSABLE;
    }

    treasure->collected = false;
    Status collect_status = player_try_collect(eng->player, treasure);
    treasure->collected = true;
    if (collect_status != OK) {
        return collect_status;
    }
    return OK;
}

static Room *find_room_by_id(const Graph *graph, int room_id) {
    const void * const *payloads = NULL;
    int count = 0;
    if (graph == NULL) {
        return NULL;
    }
    if (graph_get_all_payloads(graph, &payloads, &count) != GRAPH_STATUS_OK) {
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        Room *room = (Room *)payloads[i];
        if (room != NULL && room->id == room_id) {
            return room;
        }
    }
    return NULL;
}

Status game_engine_total_treasures(const GameEngine *eng, int *count_out){
    //Validate inputs 
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (count_out == NULL) {
        return NULL_POINTER;
    }

    //Fetch all room payloads from the graph 
    const void * const *payloads = NULL;
    int room_count = 0;
    if (graph_get_all_payloads(eng->graph, &payloads, &room_count) != GRAPH_STATUS_OK) {
        return INTERNAL_ERROR;
    }

    // Sum treasure_count across every room 
    int total = 0;
    for (int i = 0; i < room_count; i++) {
        const Room *r = (const Room *)payloads[i];
        if (r != NULL) {
            total += r->treasure_count;
        }
    }
    *count_out = total;
    return OK;
}
// I had it write to a struct using static vars but failled linter and could not find a better way to make it work
// like that so instead we just store and update a csv every move
Status game_engine_undo_move(GameEngine *eng) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    int px = 0;
    int py = 0;
    int proom = 0;
    int tid = 0;
    int tx = 0;
    int ty = 0;
    int push_id = 0;
    int push_x = 0;
    int push_y = 0;
    if (!undo_load(&px, &py, &proom, &tid, &tx, &ty, &push_id, &push_x, &push_y)) {
        return ROOM_IMPASSABLE;
    }
    Room *cur = find_room_by_id(eng->graph, player_get_room(eng->player));
    if (cur == NULL) {
        return GE_NO_SUCH_ROOM;
    }
    player_move_to_room(eng->player, proom);
    player_set_position(eng->player, px, py);
    if (push_id != -1) {
        cur->pushables[push_id].x = push_x;
        cur->pushables[push_id].y = push_y;
    }
    if (tid != -1) {
        for (int i = 0; i < cur->treasure_count; i++) {
            if (cur->treasures[i].id == tid) {
                cur->treasures[i].collected = false;
                cur->treasures[i].x = tx;
                cur->treasures[i].y = ty;
                break;
            }
        }
        player_uncollect(eng->player, tid);
    }
    undo_clear();
    return OK;
}

static void undo_save(int px, int py, int proom, int tid, int tx, int ty,int push_id, int push_x, int push_y) {
    FILE *f = fopen("undo.csv", "w");
    (void)fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d,%d", px, py, proom, tid, tx, ty, push_id, push_x, push_y);
    (void)fclose(f);
}
// https://www.w3schools.com/c/ref_string_strtok.php
static int undo_load(int *px, int *py, int *proom, int *tid, int *tx, int *ty, int *push_id, int *push_x, int *push_y) {
    char buf[128];
    FILE *f = fopen("undo.csv", "r");
    if (f == NULL) return 0;
    if (fgets(buf, sizeof(buf), f) == NULL) {
        (void)fclose(f);
        return 0;
    }
    (void)fclose(f);
    //p goes through the buffer
    char *p = buf;
    char *end = NULL;
    int vals[9];
    for (int i = 0; i < 9; i++) {
        // parse the next int e
        vals[i] = (int)strtol(p, &end, 10);
        // if end == p, no digits were consumed — file is malformed */
        if (end == p){

         return 0;
        }
        // advance past the parsed number 
        p = end;
        // skip the comma separator between values 
        if (*p == ',') {
            p++;
    }
}
    *px = vals[0]; *py = vals[1]; *proom = vals[2];
    *tid = vals[3]; *tx = vals[4]; *ty = vals[5];
    *push_id = vals[6]; *push_x = vals[7]; *push_y = vals[8];
    return 1;
}

static void undo_clear(void) {
    (void)remove("undo.csv");
}

Status game_engine_get_charset(const GameEngine *eng,char *wall_out,char *floor_out,char *player_out,char *pushable_out,char *treasure_out, char *portal_out) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    
    if (floor_out)  *floor_out = eng->charset.floor;
    if (player_out) *player_out = eng->charset.player;
    if (pushable_out) *pushable_out = eng->charset.pushable;
    if (treasure_out) *treasure_out = eng->charset.treasure;
   
    if (wall_out) *wall_out  = eng->charset.wall;
    if (portal_out) *portal_out = eng->charset.portal;
    return OK;
}

Status game_engine_room_reset(GameEngine *eng) {
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (eng->graph == NULL || eng->player == NULL) {
        return GE_NO_SUCH_ROOM;
    }

    
Room *cur = find_room_by_id(eng->graph, player_get_room(eng-> player));

    
        for (int j = 0; j < cur->pushable_count; j++) {
            cur->pushables[j].x = cur->pushables[j].initial_x;
            cur->pushables[j].y = cur->pushables[j].initial_y;
        }
        for (int j = 0; j < cur->treasure_count; j++) {
            cur->treasures[j].collected = false;
            cur->treasures[j].x = cur->treasures[j].initial_x;
            cur->treasures[j].y = cur->treasures[j].initial_y;
            player_uncollect(eng->player, cur->treasures[j].id);
        }
        
    

     int sx = 0;
     int sy = 0;
    if (room_get_start_position(cur, &sx, &sy) != OK) return INTERNAL_ERROR;
    return player_reset_to_start(eng->player, cur->id, sx, sy);
    return OK;
}


