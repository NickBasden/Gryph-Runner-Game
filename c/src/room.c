#include "room.h"
#include <stdlib.h>
#include <string.h>
#include "graph.h"

bool pushable(const Room *r, int x, int y, int *out_id);
bool find_port(const Room *r, int x, int y, int *out_id);
bool find_treasure(const Room *r, int x, int y, int *out_id);


/* ============================================================
 * Room 
 *
 * A Room represents a single puzzle space.
 *
 * Properties:
 *   • Fixed dimensions and layout
 *     • Think of it as a grid of tiles
 *   • Static portals
 *   • Dynamic treasure (removed when collected)
 *
 * Design constraints:
 *   • Rooms never store Player pointers
 *   • Rooms never store pointers to other Rooms
 *   
 *
 * Ownership:
 *   • Rooms are created and owned by the world loader / game engine
 *   • All memory inside a Room is freed by room_destroy. 
 * ============================================================ */



/*
 * Create a new Room with the given identity and dimensions.
 * - You need to allocate the Room and the name. 
 * - The room name must be a copy of the name argument.
 * - All the other pointers must be set to NULL. They will be initialized 
 *   using the relevant setter functions, which are described below
 *
 * Parameters:
 *   id:
 *     Unique room ID.
 *   name:
 *     Room name (room owns the memory).
 *   width, height:
 *     Room dimensions
 *
 * Preconditions:
 *   No preconditions. name may be NULL.
 *
 * Postconditions:
 *   On success, returns a newly allocated Room with a correctly set name.
 *   All other pointers in the Room must be initialized to NULL.
 *
 * Returns:
 *   Newly allocated Room on success
 *   NULL on allocation failure
 */
Room*room_create(int id, const char *name, int width, int height){
	if (width < 1) {
	        width = 1;
	    }
	    if (height < 1) {
	        height = 1;
	    }
    Room *new_room = malloc (sizeof(Room));
    if (new_room == NULL){
        return NULL;
    }
    new_room->id = id;

    if (name != NULL){
        new_room->name = malloc (sizeof (char) * (strlen(name) + 1));
        if (new_room->name == NULL){
            free (new_room);
            return NULL;
        }
        strcpy (new_room->name, name);// come name to the new room
    } else {
        new_room->name = NULL;
    }
    // if (width < 1) width = 1;
    // if (height < 1) height = 1;

// constuctor 
    new_room->width = width;
    new_room->height = height;
    new_room->floor_grid = NULL;
    new_room->portals = NULL;
    new_room->portal_count = 0;
    new_room->treasures = NULL;
    new_room->treasure_count = 0;
    new_room->pushables = NULL;
    new_room->pushable_count = 0;
    new_room->switches = NULL;
    new_room->switch_count = 0;
    new_room->neighbors = NULL;
    new_room->neighbor_count = 0;

    return new_room;


}
/*
 * Render the room into a pre-allocated buffer.
 *
 * Produces a "framebuffer" - a flat character array with NO linefeeds.
 * This allows easy overlay of dynamic entities (like the player) by the
 * game engine before formatting the final display string.
 *
 * Rendering is layered:
 *   1. Base layer: Use floor_grid to render walls and floors
 *      - floor_grid[i] == true  → render charset->floor
 *      - floor_grid[i] == false → render charset->wall
 *      - If floor_grid is NULL, assume perimeter walls with open interior
 *   2. Overlay treasures at their positions (if not collected)
 *   3. Overlay portals at their positions
 *
 * The buffer uses simple 2D-to-1D indexing: buffer[y * width + x].
 * Does NOT render the player - that's done by the game engine.
 *
 * Parameters:
 *   r:
 *     The room to render.
 *   charset:
 *     Character set for rendering.
 *   buffer:
 *     Pre-allocated buffer of exactly width * height bytes (no linefeeds).
 *   buffer_width, buffer_height:
 *     Must match room dimensions.
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if room, charset, or buffer is NULL
 *   INVALID_ARGUMENT if buffer dimensions don't match room dimensions
 */
Status room_render(const Room *r,
                   const Charset *charset,
                   char *buffer,
                   int buffer_width,
                   int buffer_height) {
    
    if (r == NULL || charset == NULL || buffer == NULL) {
        return INVALID_ARGUMENT;
    }

    if (buffer_height * buffer_width != r->width * r->height) {
         return INVALID_ARGUMENT;
    }

   
    for (int i = 0; i < buffer_width * buffer_height; i++) {
        if (r->floor_grid != NULL) {
            if (r->floor_grid[i]) {
    buffer[i] = charset->floor;
} else {
    buffer[i] = charset->wall;
}
        } 
    }

    
    for (int i = 0; i < r->portal_count; i++) {
        int x = r->portals[i].x;
        int y = r->portals[i].y;
        if (x >= 0 && x < buffer_width && y >= 0 && y < buffer_height) {
            buffer[y * buffer_width + x] = charset->portal;
        }
    }

  
    for (int i = 0; i < r->treasure_count; i++) {
        if (!r->treasures[i].collected) {
            int x = r->treasures[i].x;
            int y = r->treasures[i].y;
            if (x >= 0 && x < buffer_width && y >= 0 && y < buffer_height) {
                buffer[y * buffer_width + x] = charset->treasure;
            }
        }
    }

    
    for (int i = 0; i < r->pushable_count; i++) {
        int x = r->pushables[i].x;
        int y = r->pushables[i].y;
        if (x >= 0 && x < buffer_width && y >= 0 && y < buffer_height) {
            buffer[y * buffer_width + x] = charset->pushable;
        }
    }

    return OK;
}
/*
 * Retrieve the room width in tiles.
 *
 * Returns:
 *   width on success
 *   0 if r is NULL
 */
int room_get_width(const Room *r){
    if(r==NULL){
        return 0;
    }
    return r->width;  
}
/*
 * Retrieve the room height in tiles.
 *
 * Returns:
 *   height on success
 *   0 if r is NULL
 */
int room_get_height(const Room *r){
    if(r==NULL){
        return 0;
    }
    return r->height;  
}
/*
 * Set the floor grid (ownership transfers to the room). 
 *
 * Parameters:
 *   floor_grid:
 *     Array of width * height booleans (true = floor).
 *     Pass NULL to indicate implicit boundary walls.
 *
 * Preconditions:
 *   r must not be NULL.
 *   If floor_grid is non-NULL, it must be width * height entries.
 *
 * Postconditions:
 *   On success, ownership of floor_grid transfers to the room.
 *   If the floor grid in the room was previously initialized:
 *   - It must be overwritten by the new grid.
 *   - The old grid must be freed.
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if room is NULL
 */
Status room_set_floor_grid(Room *r , bool *floor_grid){
 
    if (r == NULL) return INVALID_ARGUMENT;

    free(r->floor_grid);  // free floor grid  and overwrite      
    r->floor_grid = floor_grid; 
    return OK;
}


/*
 * Set portals (ownership transfers to the room).
 *
 * Preconditions:
 *   r must not be NULL.
 *   If portal_count > 0, portals must not be NULL.
 *
 * Postconditions:
 *   On success, ownership of portals transfers to the room.
 *   If the portal array in the room was previously initialized:
 *   - It must be overwritten by the new portal array.
 *   - The new portal count must be correct.
 *   - The old portal array must be freed, along with old portal names.
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if room is NULL or parameters are inconsistent
 */
Status room_set_portals(Room *r, Portal *portals, int portal_count){
    if (r == NULL) {
        return INVALID_ARGUMENT;
    }
    if (portal_count > 0 && portals == NULL) {
        return INVALID_ARGUMENT;
    }
    if (r->portals != NULL) {// free the portals so it can be overwriten
        for (int i = 0; i < r->portal_count; ++i) {
            free(r->portals[i].name);
        }
        free(r->portals);
    }
    // re intialize portals
     r->portals = portals;
    r->portal_count = portal_count;
    return OK;
}

/*
 * Set treasures (ownership transfers to the room).
 *
 * Preconditions:
 *   r must not be NULL.
 *   If treasure_count > 0, treasures must not be NULL.
 *
 * Postconditions:
 *   On success, ownership of treasures transfers to the room.
 *   If the treasure array in the room was previously initialized:
 *   - It must be overwritten by the new treasure array.
 *   - The new treasure count must be correct.
 *   - The old treasure array must be freed, along with old treasure names.
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if room is NULL or parameters are inconsistent
 */
Status room_set_treasures(Room *r, Treasure *treasures, int treasure_count)
{
    if (r == NULL) {
        return INVALID_ARGUMENT;
    }
    if (treasure_count < 0) {
        return INVALID_ARGUMENT;
    }
    if (treasure_count > 0 && treasures == NULL) {
        return INVALID_ARGUMENT;
    }

    /* Free existing treasures owned by the room */
    if (r->treasures != NULL) {
        for (int i = 0; i < r->treasure_count; i++) {
            free(r->treasures[i].name);  /* Treasure owns name */
            r->treasures[i].name = NULL;
        }
        free(r->treasures);
        r->treasures = NULL;
        r->treasure_count = 0;
    }

    /* Transfer ownership of the new array */
    r->treasures = treasures;
    r->treasure_count = treasure_count;

    return OK;
}

/*
 * Add a treasure into the room (ownership transfers to the room).
 *
 * Preconditions:
 *   r and treasure must not be NULL.
 *
 * Postconditions:
 *   On success, ownership of the new treasure transfers to the room.
 *   The treasures array is expanded to accommodate the new treasure.
 *   The existing treasures in the room must not be affected by the addition.
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if room or treasure is NULL
 *   NO_MEMORY on allocation failure
 */
Status room_place_treasure(Room *r, const Treasure *treasure)
{
    if (r == NULL || treasure == NULL) {
        return INVALID_ARGUMENT;
    }

    Treasure *new_treasures = realloc(r->treasures, sizeof(Treasure) * (r->treasure_count + 1));// makes sure there is enough space for treasues depening on which room
    if (new_treasures == NULL) {
        return NO_MEMORY;
    }

    r->treasures = new_treasures;
    r->treasures[r->treasure_count] = *treasure; 
    r->treasure_count++;

    return OK;
}


/*
 * Check if a treasure exists at a given position.
 *
 * Returns:
 *   treasure ID if found
 *   -1 if no treasure exists or room is NULL
 */
int room_get_treasure_at(const Room *r, int x, int y){
    if (r == NULL) {
        return -1;
    }

    for (int i = 0; i < r->treasure_count; ++i) {
        if (!r->treasures[i].collected &&
            r->treasures[i].x == x &&
            r->treasures[i].y == y) {
            return r->treasures[i].id;
        }
    }

    return -1;
}
/*
 * Check if a portal exists at (x,y).
 *
 * Returns:
 *   destination room ID if found
 *   -1 if no portal exists or room is NULL
 */
int room_get_portal_destination(const Room *r, int x, int y){
    if (r == NULL) {
        return -1;
    }

    for (int i = 0; i < r->portal_count; ++i) {
        if (r->portals[i].x == x && r->portals[i].y == y) {
            return r->portals[i].target_room_id;
        }
    }

    return -1;
}
/*
 * Determine whether a tile is walkable.
 *
 * A tile is not walkable if:
 *   • Out of bounds
 *   • Wall (including interior walls)
 *
 * Returns:
 *   true if walkable
 *   false otherwise or if room is NULL
 */
bool room_is_walkable(const Room *r, int x, int y) {
    if (r == NULL || x < 0 || x >= r->width || y < 0 || y >= r->height) {
        return false;
    }
    if (room_has_pushable_at(r, x, y, NULL)) {
        return false;
    }
    if (room_get_portal_destination(r, x, y) != -1) {
        return false;
    }
    if (r->floor_grid != NULL) {
        return r->floor_grid[
            y * r->width + x];

    }
    if (x == 0 || x == r->width - 1 || y == 0 || y == r->height - 1) {
        return false;
    }
    return true;
}
void room_destroy(Room *r){
    if (r == NULL) {
        return;
    }

    free(r->name);
    free(r->floor_grid);

    if (r->portals != NULL) {
        for (int i = 0; i < r->portal_count; i++) {
            free(r->portals[i].name);
        }
    }
    free(r->portals);

    if (r->treasures != NULL) {
        for (int i = 0; i < r->treasure_count; i++) {
            free(r->treasures[i].name);
        }
    }
    free(r->treasures);

    if (r->pushables != NULL) {
        for (int i = 0; i < r->pushable_count; i++) {
            free(r->pushables[i].name);
        }
    }
    free(r->pushables);

    free(r->switches);
    free(r->neighbors);
    free(r);
}

/*
 * Classify a tile and optionally return an associated ID.
 *
 * If out_id is non-NULL and the tile contains:
 *   • treasure: out_id receives treasure ID
 *   • portal: out_id receives destination room ID
 *
 * Returns:
 *   ROOM_TILE_INVALID for out-of-bounds or if room is NULL
 *   ROOM_TILE_WALL for walls
 *   ROOM_TILE_FLOOR for empty walkable tiles
 *   ROOM_TILE_TREASURE or ROOM_TILE_PORTAL as appropriate
 */
RoomTileType room_classify_tile(const Room *r, int x, int y, int *out_id) {
    if (!r || x < 0 || x >= r->width || y < 0 || y >= r->height) {
        if (out_id) *out_id = -1;
        return ROOM_TILE_INVALID;
    }

    if (pushable(r, x, y, out_id)) {
        return ROOM_TILE_PUSHABLE;
    }

    if (find_port(r, x, y, out_id)) {
        return ROOM_TILE_PORTAL;
    }

    if (find_treasure(r, x, y, out_id)) {
        return ROOM_TILE_TREASURE;
    }

    if (out_id) {
        *out_id = -1;
    }

    if (r->floor_grid) {
        return r->floor_grid[y * r->width + x] ? ROOM_TILE_FLOOR : ROOM_TILE_WALL;
    }

    if (x == 0 || x == r->width - 1 || y == 0 || y == r->height - 1) {
        return ROOM_TILE_WALL;
    }

    return ROOM_TILE_FLOOR;
}
      
/*
 * Determine a valid starting position in the room.
 *
 * Preference:
 *   1. First portal location
 *   2. Any interior walkable tile
 *
 * Returns:
 *   OK on success (x_out and y_out are set)
 *   INVALID_ARGUMENT if room or output pointers are NULL
 *   ROOM_NOT_FOUND if no valid starting position exists
 */
Status room_get_start_position(const Room *r, int *x_out, int *y_out) {
    if (r == NULL || x_out == NULL || y_out == NULL) {
        return INVALID_ARGUMENT;
    }
    if (r->portal_count > 0) {
        *x_out = r->portals[0].x;
        *y_out = r->portals[0].y;
        return OK;
    }
    for (int row = 0; row < r->height; ++row) {
        for (int col = 0; col < r->width; ++col) {
            if (room_is_walkable(r, col, row)) {
                *x_out = col;
                *y_out = row;
                return OK;
            }
        }
    }
    return ROOM_NOT_FOUND;
}

                                      
// ********************** ADDED FOR A2 **********************
// **********************************************************

/* ============================================================
 * Additional Room and Treasure functions
 * ============================================================ */


/*
 * Retrieve the Unique room ID.
 *
 * Returns:
 *   ID on success
 *   -1 if r is NULL
 */

int room_get_id(const Room *r){
    if (r == NULL) {
        return -1;
    }
    return r->id;
}

/*
 * Remove a treasure from the room by ID.
 *
 * Preconditions:
 *   r and treasure_out are not NULL 
 *   treasure_id is not negative
 *
 * Parameters:
 *   treasure_out: receives a pointer to the room-owned Treasure on success
 *
 * Returns:
 *   OK on success (treasure_out is set)
 *   INVALID_ARGUMENT if r or treasure_out is NULL, or treasure already collected
 *   ROOM_NOT_FOUND if treasure_id does not exist in the room
 *
 * Postconditions:
 *   If the treasure was found, its .collected status was set to true
 *   No other Room data has been modified in any way
 *
 * Ownership:
 *   The room retains ownership of the Treasure. Callers must NOT free it.
 */
Status room_pick_up_treasure(Room *r, int treasure_id, Treasure **treasure_out){
    if (r ==NULL || treasure_out == NULL ) {
        return INVALID_ARGUMENT;
    }
    if (treasure_id < 0) {
        return INVALID_ARGUMENT;
    }
    for (int i = 0; i < r->treasure_count; i++){
        if (r->treasures[i].id == treasure_id){
            if (r->treasures[i].collected == true){
                return INVALID_ARGUMENT;
            }
            r->treasures[i].collected = true;
            *treasure_out = &r->treasures[i];
            return OK;
        }
    }
    return ROOM_NOT_FOUND;
}


/*
 * Free a heap-allocated Treasure (if one was ever created).
 *
 * Note:
 *   This is not room-prefixed because treasure lifetimes may need to be
 *   managed outside the Room API.
 *   Room-owned treasures should NOT be freed with this function.
 *   This function might be useful in A3.
 */
void destroy_treasure(Treasure *t){
    if (t != NULL) {
        free(t->name);
        free(t);
    }
}

/* ============================================================
 * Pushables
 * ============================================================ */

/*
 * Check whether a pushable exists at (x,y).
 *
 * Preconditions:
 *   r is not NULL 
 *
 * Returns:
 *   true if a pushable exists at the specified coordinates
 *   false if it does not, or on invalid arguments
 *
 * Postconditions:
 *   If pushable_idx_out is non-NULL, it receives the pushable index used 
 *   internally by the room.
 */
bool room_has_pushable_at(const Room *r,  int x,  int y, int *pushable_idx_out){
    if (r == NULL) {
        return false;
    }
    for (int i = 0; i < r->pushable_count; i++) {
        if (r->pushables[i].x == x && r->pushables[i].y == y) {
            if (pushable_idx_out != NULL) {
                *pushable_idx_out = i;
            }
            return true;
        }
    }
    return false;
 }

/*
 * Attempt to push a pushable in the given direction.
 *
 * Preconditions:
 *   r is not NULL 
 *   pushable_idx is not negative and is less than r->pushable_count
 *   dir is a valid member of the enum type Direction
 *
 * Returns:
 *   OK on success
 *   ROOM_IMPASSABLE if blocked
 *   INVALID_ARGUMENT if arguments are invalid
 *
 * Postconditions:
 *   If push was possible, the pushable's x and y coordinates in r->pushables
 *   have been correctly updated - i.e. the obstacle was pushed
 */
Status room_try_push(Room *r, int pushable_idx, Direction dir) {
    if (r == NULL || pushable_idx < 0 || pushable_idx >= r->pushable_count) {
        return INVALID_ARGUMENT;
    }
    
    Pushable *p = &r->pushables[pushable_idx];
    int new_x = p->x;
    int new_y = p->y;

    switch (dir) {
        case DIR_NORTH: new_y -= 1; break;
        case DIR_SOUTH: new_y += 1; break;
        case DIR_EAST:  new_x += 1; break;
        case DIR_WEST:  new_x -= 1; break;
        default: return INVALID_ARGUMENT;
    }

    // Check bounds
    if (new_x < 0 || new_x >= r->width || new_y < 0 || new_y >= r->height) {
        return ROOM_IMPASSABLE;
    }

    // Check if destination is floor (no other pushables, portals, treasures)
    RoomTileType tile = room_classify_tile(r, new_x, new_y, NULL);
    if (tile != ROOM_TILE_FLOOR) {
        return ROOM_IMPASSABLE;
    }

    // Check for other pushables at destination
    for (int i = 0; i < r->pushable_count; i++) {
        if (i != pushable_idx && r->pushables[i].x == new_x && r->pushables[i].y == new_y) {
            return ROOM_IMPASSABLE;
        }
    }

    // Move the pushable
    p->x = new_x;
    p->y = new_y;
    return OK;
}
   

  

 bool pushable(const Room *r, int x, int y, int *out_id) {
    for (int i = 0; i < r->pushable_count; i++) {
        if (r->pushables[i].x == x && r->pushables[i].y == y) {
            if (out_id) *out_id = i;
            return true;
        }
    }
    return false;
}

bool find_port(const Room *r, int x, int y, int *out_id) {
    for (int i = 0; i < r->portal_count; i++) {
        if (r->portals[i].x == x && r->portals[i].y == y) {
            if (out_id) *out_id = r->portals[i].target_room_id;
            return true;
        }
    }
    return false;
}
bool find_treasure(const Room *r, int x, int y, int *out_id) {
    for (int i = 0; i < r->treasure_count; i++) {
        if (!r->treasures[i].collected &&
            r->treasures[i].x == x &&
            r->treasures[i].y == y) {
            if (out_id) *out_id = r->treasures[i].id;
            return true;
        }
    }
    return false;
}
