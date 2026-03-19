import curses
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction
from treasure_runner.models.exceptions import ImpassableError


class GameUI:
    def __init__(self, config_path, profile_path, profile=None):
        self.config_path = config_path
        self.profile_path = profile_path
        self.engine = GameEngine(config_path)
        self.profile = profile or {}

    def run(self):
        curses.wrapper(self._main)

    def _main(self, stdscr):
        curses.curs_set(0)
        stdscr.clear()
        self._splash(stdscr)

        while True:
            room_str = self.engine.render_current_room()
            stdscr.clear()
            stdscr.addstr(0, 0, room_str)
            stdscr.refresh()

            # inputs
            put = stdscr.getch()
            if put in (curses.KEY_UP, ord('w')):
                try:
                    self.engine.move_player(Direction.NORTH)
                except ImpassableError:
                    pass
            elif put in (curses.KEY_DOWN, ord('s')):
                try:
                    self.engine.move_player(Direction.SOUTH)
                except ImpassableError:
                    pass
            elif put in (curses.KEY_LEFT, ord('a')):
                try:
                    self.engine.move_player(Direction.WEST)
                except ImpassableError:
                    pass
            elif put in (curses.KEY_RIGHT, ord('d')):
                try:
                    self.engine.move_player(Direction.EAST)
                except ImpassableError:
                    pass
            elif put == ord('>'): # cant add yet come back to it
                pass
            elif put == ord('r'):
                self.engine.reset()
            elif put == ord('q'):
                self._final(stdscr)
                break

    def _splash(self, stdscr):
        stdscr.clear()
        curses.start_color()
        curses.init_pair(1, curses.COLOR_RED, curses.COLOR_BLACK)
        red = curses.color_pair(1)
        height, width = stdscr.getmaxyx()
        title = "Gryphon Run"
        hint = "Use the arrow keys or WASD to move, q to quit"
        start_msg = "Press any key to start"
        reset_msg = "Press r to reset"
        portal = "press > to move through portal"
        stdscr.addstr(height // 2 - 1, (width - len(title)) // 2, title, red)
        stdscr.addstr(height // 2, (width - len(hint)) // 2, hint, red)
        stdscr.addstr(height // 2 + 1, (width - len(reset_msg)) // 2, reset_msg, red)
        stdscr.addstr(height // 2 + 2, (width - len(portal)) // 2, portal, red)
        stdscr.addstr(height // 2 + 4, (width - len(start_msg)) // 2, start_msg, red)
        stdscr.refresh()
        stdscr.getch()

    def _final(self, stdscr):
        collected = self.engine.player.get_collected_count()
        self.profile["games_played"] = self.profile.get("games_played", 0) + 1
        if collected > self.profile.get("max_treasure_collected", 0):
            self.profile["max_treasure_collected"] = collected
        stdscr.clear()
        curses.start_color()
        curses.init_pair(1, curses.COLOR_RED, curses.COLOR_BLACK)
        red = curses.color_pair(1)
        height, width = stdscr.getmaxyx()
        statsTitle = "Stats"
        pname = f"Name: {self.profile.get('player_name', '')}"
        GP = f"Games played: {self.profile.get('games_played', 0)}"
        maxT = f"Max treasures collected: {self.profile.get('max_treasure_collected', 0)}"
        mostR = f"Most rooms completed: {self.profile.get('most_rooms_world_completed', 0)}"
        LP = f"Last played: {self.profile.get('timestamp_last_played', 'Now')}"
        end_msg = "Press any key to exit"
        stdscr.addstr(height // 2 - 3, (width - len(statsTitle)) // 2, statsTitle, red)
        stdscr.addstr(height // 2 - 2, (width - len(pname)) // 2, pname)
        stdscr.addstr(height // 2 - 1, (width - len(GP)) // 2, GP)
        stdscr.addstr(height // 2,     (width - len(maxT)) // 2, maxT)
        stdscr.addstr(height // 2 + 1, (width - len(mostR)) // 2, mostR)
        stdscr.addstr(height // 2 + 2, (width - len(LP)) // 2, LP)
        stdscr.addstr(height // 2 + 4, (width - len(end_msg)) // 2, end_msg)
        stdscr.refresh()
        stdscr.getch()
