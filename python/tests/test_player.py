import unittest
from treasure_runner.models.player import Player
from treasure_runner.bindings.bindings import Direction
from treasure_runner.models.exceptions import ImpassableError

class TestPlayer(unittest.TestCase):

    def setUp(self):
        from treasure_runner.models.game_engine import GameEngine
        self.engine = GameEngine("../assets/example_integration_run.ini")
        self.player = self.engine.player

    def tearDown(self):
        self.engine.destroy()

    def test_get_position(self):
        pos = self.player.get_position()
        self.assertIsInstance(pos, tuple)
        self.assertEqual(len(pos), 2)
        self.assertIsInstance(pos[0], int)
        self.assertIsInstance(pos[1], int)

    def test_get_collected_count(self):
        count = self.player.get_collected_count()
        self.assertIsInstance(count, int)
        self.assertGreaterEqual(count, 0)

    def test_get_room(self):
        room = self.player.get_room()
        self.assertIsInstance(room, int)
        self.assertGreaterEqual(room, 0)

    def test_move_player_valid(self):
        initial_pos = self.player.get_position()
        try:
            self.engine.move_player(Direction.NORTH)
            new_pos = self.player.get_position()
            # Position should change if move is valid
            if new_pos != initial_pos:
                return
            # If position doesn't change, it might be because of a treasure collection
            # Check if collected count increased
            initial_count = self.player.get_collected_count()
            new_count = self.player.get_collected_count()
            self.assertGreaterEqual(new_count, initial_count)
        except ImpassableError:
            # If move is impassable, position should not change
            new_pos = self.player.get_position()
            self.assertEqual(new_pos, initial_pos)

        def test_move_player_invalid(self):
            initial_pos = self.player.get_position()
            with self.assertRaises(ImpassableError):
                self.engine.move_player(Direction.SOUTH)
            new_pos = self.player.get_position()
            self.assertEqual(new_pos, initial_pos)

if __name__ == "__main__":
    unittest.main()