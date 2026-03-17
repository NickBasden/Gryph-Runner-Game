#include <check.h>
#include <stdlib.h>
#include "types.h"
#include "room.h"   // For room_get_width
#include "graph.h"  // For graph_destroy
#include "world_loader.h"

//For A2 need to add tests like load empty
// test load of multiple rooms
// test if charset is correct

START_TEST(test_load_success) {
    Graph *g = NULL;
    Room *first = NULL;
    int num_rooms = 0;
    Charset charset;

// load the world from starter ini
Status status = loader_load_world("../assets/starter.ini", &g, &first, &num_rooms, &charset);

    ck_assert_int_eq(status, OK);// check that it loaded
    
    ck_assert_ptr_nonnull(g);// check that the graph is created
    ck_assert_ptr_nonnull(first);// check that that r1 is not null
    ck_assert_int_gt(num_rooms, 0);// check that num room is o
    
    // Check if charset was actually filled
    ck_assert_int_ne(charset.floor, 0); //ne = !=

   
}
END_TEST

//
START_TEST(test_load_deep_copy) {
    Graph *g = NULL;
    Room *first = NULL;
    int num_rooms = 0;
    Charset charset;

    // load the world data
Status status = loader_load_world("../assets/starter.ini", &g, &first, &num_rooms, &charset);
    
    // checks if config is valid
    ck_assert_int_eq(status, OK); 
  
    ck_assert_ptr_nonnull(first->floor_grid);  //Take the floor deep copied from world loader and try to access it
    // so we know copy was successfull

    if (g) graph_destroy(g);
}
END_TEST

START_TEST(test_load_invalid_file) {
    Graph *g = NULL;
    Room *first = NULL;
    int num_rooms = 0;
    Charset charset;

    Status status = loader_load_world("garbage.ini", &g, &first, &num_rooms, &charset);
    
    ck_assert_int_eq(status, WL_ERR_CONFIG);
    ck_assert_ptr_null(g);
}
END_TEST

START_TEST(test_load_empty_file) {
    Graph *g = NULL;
    Room *first = NULL;
    int num_rooms = 0;
    Charset charset;

    Status status = loader_load_world("../assets/example_integration_run.ini", &g, &first, &num_rooms, &charset);
    
    ck_assert_int_eq(status, OK);
    ck_assert_ptr_nonnull(g);
    ck_assert_ptr_nonnull(first);
    ck_assert_int_gt(num_rooms, 0);

    if (g) {
        graph_destroy(g);
    }
}
END_TEST

START_TEST(test_load_MultiROOMS){
    Graph *g = NULL;
    Room *first = NULL;
    int num_rooms = 0;
    Charset charset;

    Status status = loader_load_world("../assets/example_integration_run.ini", &g, &first, &num_rooms, &charset);
    
    ck_assert_int_eq(status, OK);
    ck_assert_ptr_nonnull(g);
    ck_assert_ptr_nonnull(first);
    ck_assert_int_gt(num_rooms, 0); // check that at least one room was loaded

    if (g) graph_destroy(g);
}
END_TEST

START_TEST(test_load_charset) {
    Graph *g = NULL;
    Room *first = NULL;
    int num_rooms = 0;
    Charset charset;

    Status status = loader_load_world("../assets/starter.ini", &g, &first, &num_rooms, &charset);
    
    ck_assert_int_eq(status, OK);
    ck_assert_int_ne(charset.wall, 0); // check that charset was filled
    ck_assert_int_ne(charset.floor, 0);
    ck_assert_int_ne(charset.player, 0);
    ck_assert_int_ne(charset.treasure, 0);
    ck_assert_int_ne(charset.portal, 0);
    ck_assert_int_ne(charset.pushable, 0);

    if (g) graph_destroy(g);
}




Suite *loader_suite(void) {
    Suite *s = suite_create("Load");
    TCase *tc = tcase_create("Core");

    tcase_add_test(tc, test_load_success);
    tcase_add_test(tc, test_load_deep_copy);
    tcase_add_test(tc, test_load_invalid_file);
    tcase_add_test(tc, test_load_empty_file);
    tcase_add_test(tc, test_load_MultiROOMS);
    tcase_add_test(tc, test_load_charset);
    
   
    suite_add_tcase(s, tc);
    return s;
}
