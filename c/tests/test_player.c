#include <check.h>
#include <stdlib.h>

#include "player.h"
#include "types.h"

// ADD for A2
// move player to invaild room
// Set player position to high values
// create two players in the same room
START_TEST(player_created) {

    Player *p = NULL;

    // Create player in room 0 at position (0,0)
    Status status = player_create(0, 0, 0, &p);

    // Verify creation succeeded
    ck_assert_int_eq(status, OK);

    // Verify memory was allocated
    ck_assert_ptr_nonnull(p);

    //
    ck_assert_int_eq(player_get_room(p), 0);

    int x = -1;
    int y = -1;

    // Get position once
    status = player_get_position(p, &x, &y);

    // Verify function succeeded
    ck_assert_int_eq(status, OK);

    // Verify coordinates are correct
    ck_assert_int_eq(x, 0);
    ck_assert_int_eq(y, 0);

    
    player_destroy(p);

}
END_TEST

// create the person at negative values
START_TEST(player_create_negative_coords) {
    Player *p = NULL;
    Status status = player_create(0, -5, -10, &p);
    
    ck_assert_int_eq(status, OK);
    
    int x = 0, y = 0;
    // get the position and check if it is the same coords
    player_get_position(p, &x, &y);
    
    ck_assert_int_eq(x, -5);
    ck_assert_int_eq(y, -10);
    
    player_destroy(p);
}
END_TEST





// set the player to a positive pos 
START_TEST(test_get_player_pos){
    Player *p = NULL;
    player_create(0, 15, 25, &p);
    
    int x = -1, y = -1;
    Status status = player_get_position(p, &x, &y);
    
    ck_assert_int_eq(status, OK);
    ck_assert_int_eq(x, 15);
    ck_assert_int_eq(y, 25);
    
    player_destroy(p);
}
END_TEST

START_TEST(test_player_getRoom){
    Player *p = NULL;
    int expected_room = 2;
    // create a player in room 2
    player_create(expected_room, 0, 0, &p);
    // get the room of the player and see if room matches
    int actual_room = player_get_room(p);
    
    ck_assert_int_eq(actual_room, expected_room);
    
    player_destroy(p);
}
END_TEST


// Set the player to a positive pos
START_TEST(Test_set_pos){
Player *p = NULL;
    player_create(0, 0, 0, &p);
    
    // update the player position
    Status status = player_set_position(p, 10, 20);
    ck_assert_int_eq(status, OK);
    
    int x = 0, y = 0;
// get the player pos to see if the player matches new positiion
    player_get_position(p, &x, &y);
    
    ck_assert_int_eq(x, 10);
    ck_assert_int_eq(y, 20);
    
    player_destroy(p);
}
END_TEST

//Start the player in one room and then move it to another room
START_TEST(test_move_player_room){
Player *p = NULL;

    player_create(1, 0, 0, &p); // Start in Room 1
    
    Status status = player_move_to_room(p, 5); // Move to Room 5
    ck_assert_int_eq(status, OK);
    // check to see if player is in room 5
    ck_assert_int_eq(player_get_room(p), 5);
    
    player_destroy(p);
}
END_TEST

// create the player at a non 0 starting point
START_TEST(test_reset){
Player *p = NULL;
    player_create(0, 50, 50, &p);
    
    // update the new position to 0
    player_set_position(p, 0, 0);
    
    int x, y;
    // check so see if moved to 0
    player_get_position(p, &x, &y);
    ck_assert_int_eq(x, 0);
    ck_assert_int_eq(y, 0);
    
    player_destroy(p);
}
END_TEST

START_TEST(moveToInvalidRoom){
    Player *p = NULL;
    player_create(0, 0, 0, &p);
    
    // try to move to an invalid room
    Status status = player_move_to_room(p, -1);
    ck_assert_int_eq(status, OK); // API accepts room IDs as-is
    ck_assert_int_eq(player_get_room(p), -1);
    
    player_destroy(p);
}
END_TEST

START_TEST(setPosOutOfBounds){
    Player *p = NULL;
    player_create(0, 0, 0, &p);
    
    // Set position to out-of-bounds values
    Status status = player_set_position(p, 1000, 1000);
    ck_assert_int_eq(status, OK); // Should succeed but not validate position
    
    int x, y;
    player_get_position(p, &x, &y);
    
    // Check that the position was updated to the out-of-bounds values
    ck_assert_int_eq(x, 1000);
    ck_assert_int_eq(y, 1000);
    
    player_destroy(p);
}
END_TEST

START_TEST(createTwoPlayersSameRoom){
    Player *p1 = NULL;
    Player *p2 = NULL;
    
    // Create first player in room 0
    Status status1 = player_create(0, 0, 0, &p1);
    ck_assert_int_eq(status1, OK);
    
    // Create second player in the same room 0
    Status status2 = player_create(0, 5, 5, &p2);
    ck_assert_int_eq(status2, OK);
    
    // Check that both players are in the same room
    ck_assert_int_eq(player_get_room(p1), 0);
    ck_assert_int_eq(player_get_room(p2), 0);
    
    player_destroy(p1);
    player_destroy(p2);
}
END_TEST

START_TEST(test_player_reset_toStart) {
    Player *p = NULL;
    player_create(0, 10, 10, &p);
    
    // Reset the player to a new starting state
    Status status = player_reset_to_start(p, 1, 5, 5);
    ck_assert_int_eq(status, OK);
    
    // Check that the player's room and position were reset
    ck_assert_int_eq(player_get_room(p), 1);
    
    int x, y;
    player_get_position(p, &x, &y);
    ck_assert_int_eq(x, 5);
    ck_assert_int_eq(y, 5);
    
    player_destroy(p);
}
END_TEST

START_TEST(test_player_reset_toStart_nullPlayer) {
    // Attempt to reset a NULL player
    Status status = player_reset_to_start(NULL, 1, 5, 5);
    ck_assert_int_eq(status, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_destroy_valid) {
    Player *p = NULL;
    player_create(0, 0, 0, &p);
    
    // Destroy the player
    player_destroy(p);
    
    
}
END_TEST

START_TEST(test_player_collect_dupe){
    Player *p = NULL;
    Treasure t = {.collected = false};
    
    player_create(0, 0, 0, &p);
    
    // Collect the treasure for the first time
    Status status1 = player_try_collect(p, &t);
    ck_assert_int_eq(status1, OK);
    
    // Attempt to collect the same treasure again
    Status status2 = player_try_collect(p, &t);
    ck_assert_int_eq(status2, INVALID_ARGUMENT); // Should fail since it's already collected
    
    player_destroy(p);
}
END_TEST

    START_TEST(test_player_try_collect_null) {
    Player *p = NULL;
    Treasure *t = NULL;

    Status status = player_try_collect(p, t);
    ck_assert_int_eq(status, NULL_POINTER);
}
END_TEST

START_TEST(test_player_get_collected_count_empty) {
    Player *p = NULL;
    player_create(0, 0, 0, &p);
    int count = player_get_collected_count(p);
    ck_assert_int_eq(count, 0);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_get_collected_count_after_collect) {
    Player *p = NULL;
    Treasure t = {.id = 1, .collected = false};
    player_create(0, 0, 0, &p);
    player_try_collect(p, &t);
    int count = player_get_collected_count(p);
    ck_assert_int_eq(count, 1);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_has_collected) {
    Player *p = NULL;
    Treasure t = {.id = 42, .collected = false};
    player_create(0, 0, 0, &p);
    ck_assert_int_eq(player_has_collected_treasure(p, 42), 0);
    player_try_collect(p, &t);
    ck_assert_int_ne(player_has_collected_treasure(p, 42), 0);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_get_collected_treasures) {
    Player *p = NULL;
    Treasure t = {.id = 5, .collected = false};
    player_create(0, 0, 0, &p);
    player_try_collect(p, &t);
    int count = 0;
    const Treasure **list = player_get_collected_treasures(p, &count);
    ck_assert_int_eq(count, 1);
    ck_assert_ptr_nonnull(list);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_uncollect) {
    Player *p = NULL;
    Treasure t = {.id = 7, .collected = false};
    player_create(0, 0, 0, &p);
    player_try_collect(p, &t);
    ck_assert_int_eq(player_get_collected_count(p), 1);
    Status status = player_uncollect(p, 7);
    ck_assert_int_eq(status, OK);
    ck_assert_int_eq(player_get_collected_count(p), 0);
    player_destroy(p);
}
END_TEST

Suite *player_suite(void) {
    Suite *s = suite_create("Player");
    TCase *tc = tcase_create("Core");
    tcase_add_test(tc, player_created);
    tcase_add_test(tc, player_create_negative_coords);
    // tcase_add_test(tc, player_destroy_valid);
     tcase_add_test(tc,test_get_player_pos);
     tcase_add_test(tc, test_player_getRoom); 
   tcase_add_test(tc, Test_set_pos);
tcase_add_test(tc, test_move_player_room);
tcase_add_test(tc, test_reset);
tcase_add_test(tc, moveToInvalidRoom);
tcase_add_test(tc, setPosOutOfBounds);
tcase_add_test(tc, createTwoPlayersSameRoom);
tcase_add_test(tc, test_player_reset_toStart);
tcase_add_test(tc, test_player_reset_toStart_nullPlayer);
tcase_add_test(tc, test_player_destroy_valid);
tcase_add_test(tc, test_player_collect_dupe);
tcase_add_test(tc, test_player_try_collect_null);



    tcase_add_test(tc, test_player_get_collected_count_empty);
    tcase_add_test(tc, test_player_get_collected_count_after_collect);
    tcase_add_test(tc, test_player_has_collected);
    tcase_add_test(tc, test_player_get_collected_treasures);
    tcase_add_test(tc, test_player_uncollect);

    suite_add_tcase(s, tc);
    return s;
}
