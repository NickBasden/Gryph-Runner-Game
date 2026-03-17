#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "room.h"
#include "world_loader.h"
#include "datagen.h"
#include "graph.h"

static Status load_portals(Room *new_room, const DG_Room *room);
static Status load_treasures(Room *new_room, const DG_Room *room);
static Status load_pushables(Room *new_room, const DG_Room *room);
static Status load_switches(Room *new_room, const DG_Room *room);
static Status copy_floor_grid(Room *new_room, const DG_Room *room);

// added comapre and dis functions from A0
static int room_compare_fn(const void *a, const void *b)
{
    const Room *ra = (const Room *)a;
    const Room *rb = (const Room *)b;

    if (ra->id < rb->id){
         return -1;
    }
    if (ra->id > rb->id){
        return 1;
    }
    return 0;
}
static void room_destroy_fn(void *payload)
{
    room_destroy((Room *)payload);
}

/*Load a world by:
 *   1. Passing the config file to datagen
 *   2. Iterating through datagen output
 *   3. Deep-copying datagen data to add to Room structs
 *   4. Building a connectivity graph of Room structs and returning it to the game engine
 *   5. Passing the charset back to the game engine
 *
 * Parameters:
 *   config_file:
 *     Path to the datagen configuration file.
 *
 * Outputs:
 *   graph_out:
 *     On success, receives a pointer to a newly created Graph.
 *
 *   first_room_out:
 *     On success, receives a pointer to the first room inserted
 *     into the graph.
 *
 *   num_rooms_out:
 *     On success, receives the total number of rooms loaded.
 *
 *   charset_out:
 *     On success, receives the loaded charset.
 *
 * Returns:
 *   OK on success
 *   WL_ERR_CONFIG if the config path is invalid
 *   WL_ERR_DATAGEN if datagen fails
 *   NO_MEMORY on allocation failure
 *
 * Ownership:
 *   - The caller owns the returned Graph.
 *   - All Room structs are owned by the Graph as payloads.
 *   - Destroying the Graph frees all Rooms.
 */

 // The world loader works by opening the ini file
 //starts the data gen
 // loop through the rooms and  deep copies all the info into the graph

 // The loader pulls each temporary Room from datagen, allocates a new Room
//  deep-copies floor/portal/treasure data into newly allocated memory,
// inserts that Room into the Graph, and copies Charset into charset_out.


Status loader_load_world(const char *config_file,
                         Graph **graph_out,
                         Room **first_room_out,
                         int *num_rooms_out,
                         Charset *charset_out)
{
    if (config_file == NULL || graph_out == NULL || first_room_out == NULL ||
        num_rooms_out == NULL || charset_out == NULL) {
        return INVALID_ARGUMENT;
    }

    FILE *fp = fopen(config_file, "r");
    if (fp == NULL || fclose(fp) != 0) {
        return WL_ERR_CONFIG;
    }

    *graph_out = NULL;
    *first_room_out = NULL;
    *num_rooms_out = 0;
    memset(charset_out, 0, sizeof(Charset));

    if (start_datagen(config_file) != DG_OK) {
        return WL_ERR_DATAGEN;
    }

    Graph *graph = NULL;
    if (graph_create(room_compare_fn, room_destroy_fn, &graph) != GRAPH_STATUS_OK) {
        stop_datagen();
        return NO_MEMORY;
    }

    int room_count = 0;
    Room *first_room = NULL;

    while (has_more_rooms()) {
        DG_Room room = get_next_room();
        Room *new_room = room_create(room.id, "", room.width, room.height);
        if (new_room == NULL) {
            graph_destroy(graph);
            stop_datagen();
            return NO_MEMORY;
        }

        if (copy_floor_grid(new_room, &room) != OK ||
            load_portals(new_room, &room) != OK ||
            load_treasures(new_room, &room) != OK ||
            load_pushables(new_room, &room) != OK ||
            load_switches(new_room, &room) != OK) {
            room_destroy(new_room);
            graph_destroy(graph);
            stop_datagen();
            return NO_MEMORY;
        }

        if (graph_insert(graph, new_room) != GRAPH_STATUS_OK) {
            room_destroy(new_room);
            graph_destroy(graph);
            stop_datagen();
            return NO_MEMORY;
        }

        if (room_count == 0) {
            first_room = new_room;
        }
        room_count++;
    }

    *graph_out = graph;
    *first_room_out = first_room;
    *num_rooms_out = room_count;

    const DG_Charset *dgcs = dg_get_charset();
    if (dgcs != NULL) {
        charset_out->wall = dgcs->wall;
        charset_out->floor = dgcs->floor;
        charset_out->player = dgcs->player;
        charset_out->treasure = dgcs->treasure;
        charset_out->portal = dgcs->portal;
        charset_out->pushable = dgcs->pushable;
    }

    stop_datagen();
    return OK;
}

static Status copy_floor_grid(Room *new_room, const DG_Room *room) {
    if (room->floor_grid == NULL) {
        new_room->floor_grid = NULL;
        return OK;
    }

    size_t size = (size_t)room->width * (size_t)room->height;
    new_room->floor_grid = malloc(size);
    if (new_room->floor_grid == NULL) {
        return NO_MEMORY;
    }
    memcpy(new_room->floor_grid, room->floor_grid, size);
    return OK;
}

static Status load_portals(Room *new_room, const DG_Room *room) {
    if (room->portal_count == 0) {
        return OK;}
    Portal *p = malloc(sizeof(Portal) * room->portal_count);
    if (!p) {
    return NO_MEMORY;
    }
    for (int i = 0; i < room->portal_count; i++) {
        p[i].id = room->portals[i].id;
        p[i].name = NULL;
        p[i].x = room->portals[i].x;
        p[i].y = room->portals[i].y;
        p[i].target_room_id = room->portals[i].neighbor_id;
        p[i].gated = (room->portals[i].required_switch_id != -1);
        p[i].required_switch_id = room->portals[i].required_switch_id;
    }
    room_set_portals(new_room, p, room->portal_count);
    return OK;
}

Status load_treasures(Room *new_room, const DG_Room *room) {
    if (room->treasure_count == 0) {
        return OK;
    }
    Treasure *t = malloc(sizeof(Treasure) * room->treasure_count);
    if (!t) {
        return NO_MEMORY;
    }
    for (int i = 0; i < room->treasure_count; i++) {
        t[i].id = room->treasures[i].global_id;
        t[i].x = room->treasures[i].x;
        t[i].y = room->treasures[i].y;
        t[i].initial_x = room->treasures[i].x;
        t[i].initial_y = room->treasures[i].y;
        t[i].starting_room_id = room->id;
        t[i].collected = false;
        if (room->treasures[i].name != NULL) {
            t[i].name = malloc(strlen(room->treasures[i].name) + 1);
            if (!t[i].name) {
                for (int j = 0; j < i; j++) free(t[j].name);
                free(t);
                return NO_MEMORY;
            }
            strcpy(t[i].name, room->treasures[i].name);
        } else {
            t[i].name = NULL;
        }
    }
    room_set_treasures(new_room, t, room->treasure_count);
    return OK;
}

Status load_pushables(Room *new_room, const DG_Room *room) {
    if (room->pushable_count == 0) {
        return OK;
    }
    Pushable *pb = malloc(sizeof(Pushable) * room->pushable_count);
    if (!pb) {
        return NO_MEMORY;
    }
    for (int i = 0; i < room->pushable_count; i++) {
        pb[i].id = room->pushables[i].id;
        pb[i].x = room->pushables[i].x;
        pb[i].y = room->pushables[i].y;
        pb[i].initial_x = room->pushables[i].x;
        pb[i].initial_y = room->pushables[i].y;
        if (room->pushables[i].name != NULL) {
            pb[i].name = malloc(strlen(room->pushables[i].name) + 1);
            if (!pb[i].name) {
                for (int j = 0; j < i; j++) {
                    free(pb[j].name);
                }
                free(pb);
                return NO_MEMORY;
            }
            strcpy(pb[i].name, room->pushables[i].name);
        } else {
            pb[i].name = NULL;
        }
    }
    new_room->pushables = pb;
    new_room->pushable_count = room->pushable_count;
    return OK;
}

Status load_switches(Room *new_room, const DG_Room *room) {
    if (room->switch_count == 0) {
        return OK;
    }
    Switch *sw = malloc(sizeof(Switch) * room->switch_count);
    if (!sw) {
        return NO_MEMORY;
    }
    for (int i = 0; i < room->switch_count; i++) {
        sw[i].id = room->switches[i].id;
        sw[i].x = room->switches[i].x;
        sw[i].y = room->switches[i].y;
        sw[i].portal_id = room->switches[i].portal_id;
    }
    new_room->switches = sw;
    new_room->switch_count = room->switch_count;
    return OK;
}
               
