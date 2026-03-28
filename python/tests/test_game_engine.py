import unittest
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction
from treasure_runner.models.exceptions import ImpassableError, NoSuchRoomError, NoPortalError


class TestGameEngine(unittest.TestCase):

    def setUp(self):
        self.engine = GameEngine("../assets/example_integration_run.ini")

    def tearDown(self):
        self.engine.destroy()

    def test_move_player_valid(self):
        initial_room = self.engine.player.get_room()
        self.engine.move_player(Direction.EAST)
        new_room = self.engine.player.get_room()
        self.assertIsInstance(new_room, int)
        self.assertGreaterEqual(new_room, 0)
        self.assertGreaterEqual(initial_room, 0)

    def test_move_player_invalid(self):
        with self.assertRaises(ImpassableError):
            self.engine.move_player(Direction.SOUTH)

    def test_get_room_dimensions(self):
        width, height = self.engine.get_room_dimensions()
        self.assertGreater(width, 0)
        self.assertGreater(height, 0)

    def test_render_current_room(self):
        room_str = self.engine.render_current_room()
        self.assertIsInstance(room_str, str)
        self.assertGreater(len(room_str), 0)

    def test_get_room_count(self):
        count = self.engine.get_room_count()
        self.assertGreater(count, 0)

    def test_get_room_ids(self):
        ids = self.engine.get_room_ids()
        self.assertIsInstance(ids, list)
        self.assertGreater(len(ids), 0)

    def test_room_ids_count_matches_room_count(self):
        self.assertEqual(len(self.engine.get_room_ids()), self.engine.get_room_count())

    def test_room_dimensions_consistent(self):
        dims1 = self.engine.get_room_dimensions()
        dims2 = self.engine.get_room_dimensions()
        self.assertEqual(dims1, dims2)

    def test_player_initial_position(self):
        x, y = self.engine.player.get_position()
        self.assertIsInstance(x, int)
        self.assertIsInstance(y, int)

    def test_player_initial_collected_count(self):
        self.assertEqual(self.engine.player.get_collected_count(), 0)

    def test_player_initial_collected_treasures(self):
        treasures = self.engine.player.get_collected_treasures()
        self.assertIsInstance(treasures, list)
        self.assertEqual(len(treasures), 0)

    def test_collect_treasure_by_id_invalid(self):
        with self.assertRaises(NoSuchRoomError):
            self.engine.collect_treasure_by_id(99999)

    def test_reset_returns_player_to_start(self):
        start_room = self.engine.player.get_room()
        start_pos = self.engine.player.get_position()
        self.engine.move_player(Direction.EAST)
        self.engine.reset()
        self.assertEqual(self.engine.player.get_room(), start_room)
        self.assertEqual(self.engine.player.get_position(), start_pos)

    def test_reset_clears_collected_treasures(self):
        self.engine.move_player(Direction.EAST)
        self.engine.reset()
        self.assertEqual(self.engine.player.get_collected_count(), 0)

    def test_render_changes_after_move(self):
        before = self.engine.render_current_room()
        self.engine.move_player(Direction.EAST)
        after = self.engine.render_current_room()
        self.assertNotEqual(before, after)

    def test_render_same_after_reset(self):
        before = self.engine.render_current_room()
        self.engine.move_player(Direction.EAST)
        self.engine.reset()
        after = self.engine.render_current_room()
        self.assertEqual(before, after)

    def test_player_restore(self):
        room = self.engine.player.get_room()
        x, y = self.engine.player.get_position()
        self.engine.move_player(Direction.EAST)
        self.engine.player.restore(room, x, y)
        self.assertEqual(self.engine.player.get_room(), room)
        self.assertEqual(self.engine.player.get_position(), (x, y))

    def test_use_portal_no_portal(self):
        self.engine.move_player(Direction.EAST)
        with self.assertRaises(NoPortalError):
            self.engine.use_portal()

    def test_use_portal_changes_room(self):
        room_str = self.engine.render_current_room()
        lines = room_str.split('\n')
        portal_x, portal_y = None, None
        for y, line in enumerate(lines):
            for x, ch in enumerate(line):
                if ch == 'X':
                    portal_x, portal_y = x, y
                    break
            if portal_x is not None:
                break
        if portal_x is None:
            self.skipTest("No portal found in starting room")
        start_room = self.engine.player.get_room()
        self.engine.player.restore(start_room, portal_x, portal_y)
        self.engine.use_portal()
        self.assertNotEqual(self.engine.player.get_room(), start_room)

    def test_position_in_bounds(self):
        width, height = self.engine.get_room_dimensions()
        x, y = self.engine.player.get_position()
        self.assertGreaterEqual(x, 0)
        self.assertGreaterEqual(y, 0)
        self.assertLess(x, width)
        self.assertLess(y, height)


    def test_create_invalid_config(self):
        with self.assertRaises(Exception):
            GameEngine("nonexistent.ini")

    def test_get_charset(self):
        cs = self.engine.get_charset()
        for key in ('wall', 'floor', 'player', 'pushable', 'treasure', 'portal'):
            self.assertIn(key, cs)
            self.assertIsInstance(cs[key], str)

    def test_render_room_valid(self):
        ids = self.engine.get_room_ids()
        result = self.engine.render_room(ids[0])
        self.assertIsInstance(result, str)
        self.assertGreater(len(result), 0)

    def test_render_room_invalid(self):
        with self.assertRaises(NoSuchRoomError):
            self.engine.render_room(-999)

    def test_get_total_treasure_count(self):
        count = self.engine.get_total_treasure_count()
        self.assertIsInstance(count, int)
        self.assertGreaterEqual(count, 0)

    def test_room_reset(self):
        self.engine.move_player(Direction.EAST)
        self.engine.room_reset()
        x, y = self.engine.player.get_position()
        self.assertIsInstance(x, int)

    def test_undo_no_move(self):
        with self.assertRaises(ImpassableError):
            self.engine.undo_move()

    def test_undo_after_move(self):
        x0, y0 = self.engine.player.get_position()
        self.engine.move_player(Direction.EAST)
        self.engine.undo_move()
        self.assertEqual(self.engine.player.get_position(), (x0, y0))


if __name__ == "__main__":
    unittest.main()
