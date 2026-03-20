import unittest
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction
from treasure_runner.models.exceptions import ImpassableError

class TestGameEngine(unittest.TestCase):

    def setUp(self):
        self.engine = GameEngine("../assets/example_integration_run.ini")

    

    def test_move_player_valid(self):
        initial_room = self.engine.player.get_room()
        self.engine.move_player(Direction.NORTH)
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
        from treasure_runner.models.exceptions import RoomNotFoundError
        with self.assertRaises(RoomNotFoundError):
            self.engine.collect_treasure_by_id(99999)

    def test_reset_returns_player_to_start(self):
        start_room = self.engine.player.get_room()
        start_pos = self.engine.player.get_position()
        self.engine.move_player(Direction.NORTH)
        self.engine.reset()
        self.assertEqual(self.engine.player.get_room(), start_room)
        self.assertEqual(self.engine.player.get_position(), start_pos)

    def test_render_changes_after_move(self):
        before = self.engine.render_current_room()
        self.engine.move_player(Direction.NORTH)
        after = self.engine.render_current_room()
        self.assertNotEqual(before, after)

    def test_player_restore(self):
        room = self.engine.player.get_room()
        x, y = self.engine.player.get_position()
        self.engine.move_player(Direction.NORTH)
        self.engine.player.restore(room, x, y)
        self.assertEqual(self.engine.player.get_room(), room)
        self.assertEqual(self.engine.player.get_position(), (x, y))


if __name__ == "__main__":
    unittest.main()
