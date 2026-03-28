import os
import unittest
from unittest.mock import MagicMock, patch
from treasure_runner.ui.game_ui import GameUI
from treasure_runner.bindings.bindings import Direction


CONFIG = "../assets/starter.ini"


def make_ui(profile=None):
    if profile is None:
        profile = {"player_name": "test", "games_played": 0,
                   "max_treasure_collected": 0, "most_rooms_world_completed": 0}
    return GameUI(CONFIG, "fake.json", profile)


def print_ui(ui):
    room = ui.engine.render_current_room()
    
    print(f"  Player: {ui.profile.get('player_name', '')}  "
          f"Room: {ui.engine.player.get_room()}  "
          f"Treasure: {ui.engine.player.get_collected_count()}"
          f"/{ui.engine.get_total_treasure_count()}")
    print(f"  Message: {ui.message or '(none)'}")
    
    print(room)
    


class TestGameUIProfile(unittest.TestCase):

    def setUp(self):
        # remove any leftover undo state from previous runs
        if os.path.exists("undo.csv"):
            os.remove("undo.csv")

    def test_update_profile_increments_games_played(self):
        ui = make_ui()
        print_ui(ui)
        ui._update_profile()
        self.assertEqual(ui.profile["games_played"], 1)
        print(f"  Games Played: {ui.profile['games_played']}")

    def test_handle_undo_nothing_to_undo(self):
        ui = make_ui()
        ui._handle_undo()
        print_ui(ui)
        self.assertEqual(ui.message, "Nothing to undo!")

    def test_handle_room_reset_message(self):
        ui = make_ui()
        ui._handle_room_reset()
        print_ui(ui)
        self.assertEqual(ui.message, "Room reset!")

    def test_handle_portal_no_portal_message(self):
        ui = make_ui()
        # move off any starting portal before testing
        try:
            ui.engine.move_player(Direction.EAST)
        except Exception:
            pass
        ui._handle_portal_key()
        print_ui(ui)
        self.assertEqual(ui.message, "No portal here!")

    def test_rooms_visited_unchanged_without_portal(self):
        ui = make_ui()
        try:
            ui.engine.move_player(Direction.EAST)
        except Exception:
            pass
        initial = ui.profile.get("most_rooms_world_completed", 0)
        ui._handle_portal_key()
        print_ui(ui)
        self.assertEqual(ui.profile.get("most_rooms_world_completed", 0), initial)
        print(f"  Rooms Visited: {ui.profile.get('most_rooms_world_completed', 0)}")


    def test_rooms_visited_increases_on_portal(self):
        ui = make_ui()
        cs = ui.engine.get_charset()
        portal_char = cs['portal']
        room_str = ui.engine.render_current_room()
        lines = room_str.split('\n')
        portal_x, portal_y = None, None
        for y, line in enumerate(lines):
            for x, ch in enumerate(line):
                if ch == portal_char:
                    portal_x, portal_y = x, y
                    break
            if portal_x is not None:
                break
        if portal_x is None:
            self.skipTest("No portal found in starting room")
        start_room = ui.engine.player.get_room()
        ui.engine.player.restore(start_room, portal_x, portal_y)
        before = ui.profile.get("most_rooms_world_completed", 0)
        ui._handle_portal_key()
        print_ui(ui)
        self.assertEqual(ui.profile.get("most_rooms_world_completed", 0), before + 1)
        print(f"  Rooms Visited: {ui.profile.get('most_rooms_world_completed', 0)}")


if __name__ == "__main__":
    unittest.main()
