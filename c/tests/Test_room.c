#include <check.h>
#include <stdlib.h>
#include "types.h"

#include "graph.h"  
#include "room.h"

// For A2 add more tests like
// test set room with no portals 
// set portals with null room 
// create room with invalid dimensions

// test room creation 
START_TEST(test_room_create) {
    // create a room 
    Room *r = room_create(3, "R1", 10, 5);
    ck_assert_ptr_nonnull(r);
    // check to see if it has correct dimensions
    ck_assert_int_eq(room_get_width(r), 10);
    ck_assert_int_eq(room_get_height(r), 5);
    
    // Header says all other pointers must be NULL initially
    ck_assert_ptr_null(r->floor_grid);
    ck_assert_ptr_null(r->portals);
    ck_assert_ptr_null(r->treasures);
    
    room_destroy(r);
}
END_TEST

// create the room and check width
START_TEST(test_room_get_width){
Room *r = room_create(1, "r", 20, 10);
    ck_assert_ptr_nonnull(r);
    // check that room room is 20
    ck_assert_int_eq(room_get_width(r), 20);
    
    //should return 0 per header if there is no room
    ck_assert_int_eq(room_get_width(NULL), 0);

    room_destroy(r);
}
END_TEST

// do the same thing as above for the height
START_TEST(test_room_get_height) {
   
    int test_height = 15;
    Room *r = room_create(2, "r", 5, test_height);
    
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_get_height(r), test_height);
    
    // should return 0 per header 
    ck_assert_int_eq(room_get_height(NULL), 0);

    room_destroy(r);
}
END_TEST

START_TEST(roomWithNoPortals) {
    Room *r = room_create(1, "r", 10, 10);
    
    // set portals with null room 
    Status status = room_set_portals(NULL, NULL, 0);
    ck_assert_int_eq(status, INVALID_ARGUMENT);

    // set portals with null portals
    status = room_set_portals(r, NULL, 0);
    ck_assert_int_eq(status, OK);
    ck_assert_int_eq(r->portal_count, 0);
    ck_assert_ptr_null(r->portals);

    room_destroy(r);
}
END_TEST

START_TEST(setPNull){
    Room *r = room_create(1, "r", 10, 10);
    
    // set portals with null room 
    Status status = room_set_portals(NULL, NULL, 2);
    ck_assert_int_eq(status, INVALID_ARGUMENT);

    // set portals with null portals
    status = room_set_portals(r, NULL, 2);
    ck_assert_int_eq(status, INVALID_ARGUMENT);

    room_destroy(r);
}
END_TEST


   
// create room with portals 
START_TEST(test_room_set_portals) {
    Room *r = room_create(1, "r", 10, 10);
    
   // add to portals 
    int count = 2;
    //make room in struct for the portals 
    Portal *p_array = malloc(sizeof(Portal) * count);
    // add the first portal to room 2
    p_array[0] = (Portal){.x = 1, .y = 1, .target_room_id = 2};
    // add the second to room 3
    p_array[1] = (Portal){.x = 8, .y = 8, .target_room_id = 3};

   // set the portals
    Status status = room_set_portals(r, p_array, count);

    ck_assert_int_eq(status, OK);
    
    ck_assert_int_eq(r->portal_count, count);// check that the portal count now == 2
    ck_assert_ptr_eq(r->portals, p_array); // and check where the portals are supposed to be 

    
    

    room_destroy(r);
}
END_TEST

START_TEST(test_create_invalidDimensions) {
    // create a room with invalid dimensions
    Room *r = room_create(1, "r", -5, -10);
    ck_assert_ptr_nonnull(r); // Room should still be created, dimensions clamp to 1
    ck_assert_int_eq(room_get_width(r), 1);
    ck_assert_int_eq(room_get_height(r), 1);

    room_destroy(r);

}END_TEST

START_TEST(test_create_zeroDimensions) {
    // create a room with zero dimensions
    Room *r = room_create(1, "r", 0, 0);
    ck_assert_ptr_nonnull(r); // Room should still be created, dimensions clamp to 1
    ck_assert_int_eq(room_get_width(r), 1);
    ck_assert_int_eq(room_get_height(r), 1);

    room_destroy(r);
}END_TEST

START_TEST(test_create_largeDimensions) {
    // create a room with large dimensions
    Room *r = room_create(1, "r", 1000, 1000);
    ck_assert_ptr_nonnull(r); // Room should be created successfully
    ck_assert_int_eq(room_get_width(r), 1000);
    ck_assert_int_eq(room_get_height(r), 1000);

    room_destroy(r);
}END_TEST

START_TEST(test_create_nullName) {
    // create a room with a null name
    Room *r = room_create(1, NULL, 10, 10);
    ck_assert_ptr_nonnull(r); // Room should still be created, but name should be set to NULL
    ck_assert_ptr_null(r->name);

    room_destroy(r);
}END_TEST

START_TEST(test_get_treasure_count) {
    Room *r = room_create(1, "r", 10, 10);

    // treasure count should be 0
    ck_assert_int_eq(r->treasure_count, 0);

    room_destroy(r);
}END_TEST

START_TEST(test_get_pushable_count) {
    Room *r = room_create(1, "r", 10, 10);
    
    // pushable count should be 0
    ck_assert_int_eq(r->pushable_count, 0);

    room_destroy(r);
}END_TEST

START_TEST(test_room_destroy_null) {
    room_destroy(NULL);
}
END_TEST

START_TEST(test_getStart_room){
    Room *r = room_create(1, "r", 10, 10);
    
    // check that the room has the correct id
    ck_assert_int_eq(r->id, 1);

    room_destroy(r);
}
END_TEST

START_TEST(test_is_walkable_nullRoom) {
    // Check that NULL room is not walkable
    ck_assert(!room_is_walkable(NULL, 0, 0));
}
END_TEST

START_TEST(test_is_walkable_outOfBounds) {
    Room *r = room_create(1, "r", 10, 10);
    
    // Check out of bounds coordinates
    ck_assert(!room_is_walkable(r, -1, 0));
    ck_assert(!room_is_walkable(r, 0, -1));
    ck_assert(!room_is_walkable(r, 10, 0));
    ck_assert(!room_is_walkable(r, 0, 10));

    room_destroy(r);
}
END_TEST

START_TEST(test_is_walkable_walls) {
    Room *r = room_create(1, "r", 10, 10);
    
    // Check that the borders are not walkable 
    for (int x = 0; x < 10; x++) {
        ck_assert(!room_is_walkable(r, x, 0)); // Top wall
        ck_assert(!room_is_walkable(r, x, 9)); // Bottom wall
    }
    for (int y = 0; y < 10; y++) {
        ck_assert(!room_is_walkable(r, 0, y)); // Left wall
        ck_assert(!room_is_walkable(r, 9, y)); // Right wall
    }

    room_destroy(r);
}
END_TEST


Suite *room_suite(void) {
    Suite *s = suite_create("room");
    TCase *tc = tcase_create("Core");

    tcase_add_test(tc,test_room_create);
    tcase_add_test(tc, test_room_set_portals);
    tcase_add_test(tc, roomWithNoPortals);
    tcase_add_test(tc,test_room_get_height);
    tcase_add_test(tc,test_room_get_width);
    tcase_add_test(tc, setPNull);
    tcase_add_test(tc, test_create_invalidDimensions);
    tcase_add_test(tc, test_create_zeroDimensions);
    tcase_add_test(tc, test_create_largeDimensions);
    tcase_add_test(tc, test_create_nullName);
    tcase_add_test(tc, test_get_treasure_count);
    tcase_add_test(tc, test_get_pushable_count);
    tcase_add_test(tc, test_room_destroy_null);
    tcase_add_test(tc, test_getStart_room);
    tcase_add_test(tc, test_is_walkable_nullRoom);
    tcase_add_test(tc, test_is_walkable_outOfBounds);
    tcase_add_test(tc, test_is_walkable_walls);

 

  
    
   
    suite_add_tcase(s, tc);
    return s;
}
