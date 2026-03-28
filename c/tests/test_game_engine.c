#include <check.h>
#include <stdlib.h>
#include "game_engine.h"
#include "player.h"
#include "types.h"

//ADD For A2
// Move player in invalid dir
//move in two directions
// render multiple times
// render empty room



/* Helper to setup and teardown an engine for tests */
static GameEngine *setup_engine() {
    GameEngine *eng = NULL;
   
    game_engine_create("../assets/starter.ini", &eng);
    return eng;
}


// pass in the right ini and check
// should be the job of world loader but am going to check just in case
START_TEST(test_engine_create_success) {
    GameEngine *eng = NULL;
    // not sure how this would would when auto grader has its own ini file
    Status status = game_engine_create("../assets/starter.ini", &eng);
    // check that it was created successfully
    ck_assert_int_eq(status, OK);

    ck_assert_ptr_nonnull(eng);
    
    game_engine_destroy(eng);
}
END_TEST

// try passing in a random .ini file
START_TEST(test_engine_create_invalid_file) {
    GameEngine *eng = NULL;
    // try and create the game using the new ini 
    Status status = game_engine_create("non_existent.ini", &eng);
    // there should be an error now so I checked for it 
    ck_assert_int_eq(status, WL_ERR_CONFIG);
    ck_assert_ptr_null(eng);
}
END_TEST


// // move the player in a dir and then check that it is valid
START_TEST(test_engine_move_player_valid) {
    GameEngine *eng = setup_engine();
    ck_assert_ptr_nonnull(eng);

    Status status = game_engine_move_player(eng, DIR_EAST);  
    
    ck_assert(status == OK);

    game_engine_destroy(eng);
}


// Check to see if we are able to get the dim of the rooms 
START_TEST(test_engine_get_dimensions) {

    GameEngine *eng = setup_engine();
// set dim 
    int w = 0; 
   int h = 0;
    // get the dimensions
    Status status = game_engine_get_room_dimensions(eng, &w, &h);
    
    ck_assert_int_eq(status, OK);
    //https://libcheck.github.io/check/doc/check_html/check_4.html
    //Compares two signed integer values  and displays a predefined message with both the condition and input parameters on failure.
    // The operator used for comparison is different for each function and is indicated by the last two letters of the function name. 
    //The abbreviations eq, ne, lt, le, gt, and ge correspond to ==, !=, <, <=, >, and >= respectively.

// checks that the dimensions are > 0
    ck_assert_int_gt(w, 0);
    ck_assert_int_gt(h, 0);

    game_engine_destroy(eng);
}
END_TEST



START_TEST(test_engine_render_current) {
    
    GameEngine *eng = setup_engine();
    // create room for char
    char *rendered = NULL;
    // try and render current room into char
    Status status = game_engine_render_current_room(eng, &rendered);
    // check function worked 
    ck_assert_int_eq(status, OK);
// check if pointer has memory
    ck_assert_ptr_nonnull(rendered);
    
    // Check if the rendered string has content
    ck_assert_int_gt(strlen(rendered), 0);

    free(rendered); 
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_render_empty_room) {
    GameEngine *eng = setup_engine();
    // create room for char
    char *rendered = NULL;
    // try and render current room into char
    Status status = game_engine_render_current_room(eng, &rendered);
    // check function worked 
    ck_assert_int_eq(status, OK);
// check if pointer has memory
    ck_assert_ptr_nonnull(rendered);

    // Check if the rendered string has content
    ck_assert_int_gt(strlen(rendered), 0);

    free(rendered);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_render_invalid_room) {
    GameEngine *eng = setup_engine();
    char *rendered = NULL;
    // try and render a room that doesn't exist
    Status status = game_engine_render_room(eng, -1, &rendered);
    // check that it returns the correct error code
    ck_assert_int_eq(status, GE_NO_SUCH_ROOM);
    ck_assert_ptr_null(rendered);

    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_render_null_engine) {
    char *rendered = NULL;
    // try and render with a null engine
    Status status = game_engine_render_current_room(NULL, &rendered);
    
    ck_assert_int_eq(status, INVALID_ARGUMENT);
    ck_assert_ptr_null(rendered);
}
END_TEST

START_TEST(test_moveToWall){
    GameEngine *eng = setup_engine();
    // try and move the player into a wall
    Status status = game_engine_move_player(eng, DIR_NORTH);
    // check that it returns the correct error code
    ck_assert_int_eq(status, ROOM_IMPASSABLE);

    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_moveToPortalNoDest){
    GameEngine *eng = setup_engine();
    // try and move the player into a portal with no destination
    Status status = game_engine_move_player(eng, DIR_SOUTH);
    // check that it returns the correct error code
    ck_assert_int_eq(status, ROOM_IMPASSABLE);

    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_moveToPortalInvalidDest){
    GameEngine *eng = setup_engine();
    // try and move the player into a portal with an invalid destination
    Status status = game_engine_move_player(eng, DIR_EAST);
    ck_assert(status == OK || status == GE_NO_SUCH_ROOM);

    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_getRoomCount){
    GameEngine *eng = setup_engine();
    int count = 0;
    // try and get the room count
    Status status = game_engine_get_room_count(eng, &count);
    // check that it returns the correct error code
    ck_assert_int_eq(status, OK);
    ck_assert_int_gt(count, 0);

    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_getRoomCountNullEngine){
    int count = 0;
    // try and get the room count with a null engine
    Status status = game_engine_get_room_count(NULL, &count);
    // check that it returns the correct error code
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

// undo with no prior move should fail
START_TEST(test_undo_no_move) {
    GameEngine *eng = setup_engine();
    ck_assert_ptr_nonnull(eng);

    Status status = game_engine_undo_move(eng);
    ck_assert_int_eq(status, ROOM_IMPASSABLE);

    game_engine_destroy(eng);
}
END_TEST

// undo with null engine should return INVALID_ARGUMENT
START_TEST(test_undo_null_engine) {
    Status status = game_engine_undo_move(NULL);
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

// move then undo — player should return to original position
START_TEST(test_undo_after_move) {
    GameEngine *eng = setup_engine();
    ck_assert_ptr_nonnull(eng);

    const Player *p = game_engine_get_player(eng);
    int x_before = 0, y_before = 0;
    player_get_position(p, &x_before, &y_before);
    int room_before = player_get_room(p);

    Status move_status = game_engine_move_player(eng, DIR_EAST);
    ck_assert_int_eq(move_status, OK);

    Status undo_status = game_engine_undo_move(eng);
    ck_assert_int_eq(undo_status, OK);

    int x_after = 0, y_after = 0;
    player_get_position(p, &x_after, &y_after);
    int room_after = player_get_room(p);

    ck_assert_int_eq(x_after, x_before);
    ck_assert_int_eq(y_after, y_before);
    ck_assert_int_eq(room_after, room_before);

    game_engine_destroy(eng);
}
END_TEST

// undo twice in a row — second undo should fail (no state saved after first undo)
START_TEST(test_undo_twice) {
    GameEngine *eng = setup_engine();
    ck_assert_ptr_nonnull(eng);

    Status move_status = game_engine_move_player(eng, DIR_EAST);
    ck_assert_int_eq(move_status, OK);

    Status first_undo = game_engine_undo_move(eng);
    ck_assert_int_eq(first_undo, OK);

    Status second_undo = game_engine_undo_move(eng);
    ck_assert_int_eq(second_undo, ROOM_IMPASSABLE);

    game_engine_destroy(eng);
}
END_TEST


START_TEST(test_engine_reset) {
    GameEngine *eng = setup_engine();
    game_engine_move_player(eng, DIR_EAST);
    Status status = game_engine_reset(eng);
    ck_assert_int_eq(status, OK);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_reset_null) {
    Status status = game_engine_reset(NULL);
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_engine_total_treasures) {
    GameEngine *eng = setup_engine();
    int count = 0;
    Status status = game_engine_total_treasures(eng, &count);
    ck_assert_int_eq(status, OK);
    ck_assert_int_gt(count, 0);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_total_treasures_null) {
    int count = 0;
    Status status = game_engine_total_treasures(NULL, &count);
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_engine_collect_treasure_by_id) {
    GameEngine *eng = setup_engine();
    int total = 0;
    game_engine_total_treasures(eng, &total);
    const Player *p = game_engine_get_player(eng);
    /* walk around until a treasure is collected or exhausted */
    int collected_before = player_get_collected_count(p);
    game_engine_move_player(eng, DIR_EAST);
    game_engine_move_player(eng, DIR_SOUTH);
    /* collect_treasure_by_id with invalid id should fail gracefully */
    Status status = game_engine_collect_treasure_by_id(eng, -999);
    ck_assert_int_ne(status, OK);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_collect_treasure_null) {
    Status status = game_engine_collect_treasure_by_id(NULL, 0);
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_engine_get_charset) {
    GameEngine *eng = setup_engine();
    char wall = 0, floor = 0, player = 0, pushable = 0, treasure = 0, portal = 0;
    Status status = game_engine_get_charset(eng, &wall, &floor, &player, &pushable, &treasure, &portal);
    ck_assert_int_eq(status, OK);
    ck_assert_int_ne(wall, 0);
    ck_assert_int_ne(floor, 0);
    ck_assert_int_ne(player, 0);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_get_charset_null) {
    Status status = game_engine_get_charset(NULL, NULL, NULL, NULL, NULL, NULL, NULL);
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_engine_get_room_ids) {
    GameEngine *eng = setup_engine();
    int *ids = NULL;
    int count = 0;
    Status status = game_engine_get_room_ids(eng, &ids, &count);
    ck_assert_int_eq(status, OK);
    ck_assert_int_gt(count, 0);
    ck_assert_ptr_nonnull(ids);
    free(ids);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_room_reset) {
    GameEngine *eng = setup_engine();
    Status status = game_engine_room_reset(eng);
    ck_assert_int_eq(status, OK);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_engine_room_reset_null) {
    Status status = game_engine_room_reset(NULL);
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

Suite *game_engine_suite(void) {
    Suite *s = suite_create("GameEngine");
    TCase *tc = tcase_create("Core");

    tcase_add_test(tc, test_engine_create_success);
    tcase_add_test(tc, test_engine_create_invalid_file);
    tcase_add_test(tc, test_engine_move_player_valid);
    tcase_add_test(tc, test_engine_get_dimensions);
    tcase_add_test(tc, test_engine_render_current);
    tcase_add_test(tc, test_engine_render_empty_room);
    tcase_add_test(tc, test_engine_render_invalid_room);
    tcase_add_test(tc, test_engine_render_null_engine);
    tcase_add_test(tc, test_moveToWall);
    tcase_add_test(tc, test_moveToPortalNoDest);
    tcase_add_test(tc, test_moveToPortalInvalidDest);
    tcase_add_test(tc, test_getRoomCount);
    tcase_add_test(tc, test_getRoomCountNullEngine);
    tcase_add_test(tc, test_undo_no_move);
    tcase_add_test(tc, test_undo_null_engine);
    tcase_add_test(tc, test_undo_after_move);
    tcase_add_test(tc, test_undo_twice);


    tcase_add_test(tc, test_engine_reset);
    tcase_add_test(tc, test_engine_reset_null);
    tcase_add_test(tc, test_engine_total_treasures);
    tcase_add_test(tc, test_engine_total_treasures_null);
    tcase_add_test(tc, test_engine_collect_treasure_by_id);
    tcase_add_test(tc, test_engine_collect_treasure_null);
    tcase_add_test(tc, test_engine_get_charset);
    tcase_add_test(tc, test_engine_get_charset_null);
    tcase_add_test(tc, test_engine_get_room_ids);
    tcase_add_test(tc, test_engine_room_reset);
    tcase_add_test(tc, test_engine_room_reset_null);

    suite_add_tcase(s, tc);
    return s;
}
