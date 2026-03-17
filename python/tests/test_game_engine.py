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


if __name__ == "__main__":
    unittest.main()
