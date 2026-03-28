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
            if new_pos != initial_pos:
                return
            initial_count = self.player.get_collected_count()
            new_count = self.player.get_collected_count()
            self.assertGreaterEqual(new_count, initial_count)
        except ImpassableError:
            new_pos = self.player.get_position()
            self.assertEqual(new_pos, initial_pos)

    def test_move_player_invalid(self):
        initial_pos = self.player.get_position()
        with self.assertRaises(ImpassableError):
            self.engine.move_player(Direction.SOUTH)
        new_pos = self.player.get_position()
        self.assertEqual(new_pos, initial_pos)

    def test_initial_collected_count_is_zero(self):
        self.assertEqual(self.player.get_collected_count(), 0)

    def test_initial_collected_treasures_empty(self):
        treasures = self.player.get_collected_treasures()
        self.assertIsInstance(treasures, list)
        self.assertEqual(len(treasures), 0)

    def test_has_collected_treasure_false_initially(self):
        self.assertFalse(self.player.has_collected_treasure(0))

    def test_collected_treasures_list_length_matches_count(self):
        treasures = self.player.get_collected_treasures()
        self.assertEqual(len(treasures), self.player.get_collected_count())

    def test_restore_returns_to_position(self):
        room = self.player.get_room()
        x, y = self.player.get_position()
        self.engine.move_player(Direction.EAST)
        self.player.restore(room, x, y)
        self.assertEqual(self.player.get_room(), room)
        self.assertEqual(self.player.get_position(), (x, y))

    def test_restore_resets_collected_count(self):
        room = self.player.get_room()
        x, y = self.player.get_position()
        self.player.restore(room, x, y)
        self.assertEqual(self.player.get_collected_count(), 0)

    def test_collected_treasures_have_expected_fields(self):
        self.engine.collect_treasure_by_id(1)
        treasures = self.player.get_collected_treasures()
        if treasures:
            treasure = treasures[0]
            for field in ("id", "name", "starting_room_id", "initial_x", "initial_y", "x", "y", "collected"):
                self.assertIn(field, treasure)

    def test_collect_increases_count(self):
        self.engine.collect_treasure_by_id(1)
        self.assertGreater(self.player.get_collected_count(), 0)

    def test_has_collected_true_after_collect(self):
        self.engine.collect_treasure_by_id(1)
        self.assertTrue(self.player.has_collected_treasure(1))

    def test_position_changes_after_valid_move(self):
        initial_pos = self.player.get_position()
        self.engine.move_player(Direction.EAST)
        self.assertNotEqual(self.player.get_position(), initial_pos)

    def test_room_is_consistent_after_reset(self):
        start_room = self.player.get_room()
        self.engine.move_player(Direction.EAST)
        self.engine.reset()
        self.assertEqual(self.player.get_room(), start_room)

    def test_get_room_returns_int_after_move(self):
        self.engine.move_player(Direction.EAST)
        self.assertIsInstance(self.player.get_room(), int)

    def test_get_position_returns_int_after_move(self):
        self.engine.move_player(Direction.EAST)
        x, y = self.player.get_position()
        self.assertIsInstance(x, int)
        self.assertIsInstance(y, int)


    def test_collected_treasures_have_expected_fields(self):
        self.engine.collect_treasure_by_id(1)
        treasures = self.player.get_collected_treasures()
        if treasures:
            for field in ("id", "name", "starting_room_id", "x", "y", "collected"):
                self.assertIn(field, treasures[0])

    def test_count_matches_list_length(self):
        self.engine.collect_treasure_by_id(1)
        self.assertEqual(
            self.player.get_collected_count(),
            len(self.player.get_collected_treasures())
        )

    def test_has_collected_false_for_unknown_id(self):
        self.assertFalse(self.player.has_collected_treasure(99999))

    def test_room_consistent_after_reset(self):
        start = self.player.get_room()
        self.engine.move_player(Direction.EAST)
        self.engine.reset()
        self.assertEqual(self.player.get_room(), start)

    def test_collect_then_reset_clears_count(self):
        self.engine.collect_treasure_by_id(1)
        self.assertGreater(self.player.get_collected_count(), 0)
        self.engine.reset()
        self.assertEqual(self.player.get_collected_count(), 0)


if __name__ == "__main__":
    unittest.main()
