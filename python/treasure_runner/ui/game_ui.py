import curses
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction
from treasure_runner.models.exceptions import ImpassableError


class GameUI:
    def __init__(self, config_path, profile_path, profile=None):
        self.config_path = config_path
        self.profile_path = profile_path
        self.engine = GameEngine(config_path)
        if profile is None:
            self.profile = {}
        else:
            self.profile = profile

    def _check_resize(self, stdscr, min_h, min_w):
        """Return True and handle resize if terminal is too small, else return False."""
        term_h, term_w = stdscr.getmaxyx()
        if term_h < min_h + 5 or term_w < min_w:
            stdscr.clear()
            try:
                stdscr.addstr(int(term_h / 2), max(0, int((term_w - 22) / 2)), "Terminal too small resize")
            except curses.error:
                pass
            stdscr.refresh()
            if stdscr.getch() == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
            return True
        return False

    def _handle_input(self, stdscr, put):
        """Handle a keypress. Returns True if the game should exit."""
        if put == curses.KEY_RESIZE:
            curses.resize_term(*stdscr.getmaxyx())
        elif put in (curses.KEY_UP, ord('w')):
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
        elif put == ord('r'):
            self.engine.reset()
        elif put == ord('q'):
            self._final(stdscr)
            return True
        return False

    def run(self):
        curses.wrapper(self._main)

    def _main(self, stdscr):
        curses.curs_set(0)
        stdscr.clear()
        self._splash(stdscr)

        while True:
            room_w, room_h = self.engine.get_room_dimensions()
            if self._check_resize(stdscr, room_h, room_w):
                continue
            room_str = self.engine.render_current_room()
            stdscr.clear()
            try:
                stdscr.addstr(0, 0, room_str)
            except curses.error:
                pass
            stdscr.refresh()
            if self._handle_input(stdscr, stdscr.getch()):
                break

    def _splash(self, stdscr):
        curses.start_color()
        curses.init_pair(1, curses.COLOR_RED, curses.COLOR_BLACK)
        red = curses.color_pair(1)
        title = "Gryphon Run"
        hint = "Use the arrow keys or WASD to move, q to quit"
        start_msg = "Press any key to start"
        reset_msg = "Press r to reset"
        portal = "press > to move through portal"
        while True:
            height, width = stdscr.getmaxyx()
            stdscr.clear()
            stdscr.bkgd(' ', curses.color_pair(1))
            if self._check_resize(stdscr, 10, len(hint)):
                continue
            stdscr.addstr(int(height / 2 - 1), int((width - len(title)) / 2), title, red)
            stdscr.addstr(int(height / 2), int((width - len(hint)) / 2), hint, red)
            stdscr.addstr(int(height / 2 + 1), int((width - len(reset_msg)) / 2), reset_msg, red)
            stdscr.addstr(int(height / 2 + 2), int((width - len(portal)) / 2), portal, red)
            stdscr.addstr(int(height / 2 + 4), int((width - len(start_msg)) / 2), start_msg, red)
            stdscr.refresh()
            key = stdscr.getch()
            if key == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
                continue
            break

    def _final(self, stdscr):
        collected = self.engine.player.get_collected_count()
        self.profile["games_played"] = self.profile.get("games_played", 0) + 1
        if collected > self.profile.get("max_treasure_collected", 0):
            self.profile["max_treasure_collected"] = collected
        curses.start_color()
        curses.init_pair(1, curses.COLOR_RED, curses.COLOR_BLACK)
        red = curses.color_pair(1)
        stats_title = "Stats"
        end_msg = "Press any key to exit"
        stat_lines = [
            f"Name: {self.profile.get('player_name', '')}",
            f"Games played: {self.profile.get('games_played', 0)}",
            f"Max treasures collected: {self.profile.get('max_treasure_collected', 0)}",
            f"Most rooms completed: {self.profile.get('most_rooms_world_completed', 0)}",
            f"Last played: {self.profile.get('timestamp_last_played', 'Now')}",
        ]
        min_w = max(len(line) for line in stat_lines) + 2
        while True:
            if self._check_resize(stdscr, 10, min_w):
                continue
            height, width = stdscr.getmaxyx()
            stdscr.clear()
            stdscr.addstr(int(height / 2 - 3), int((width - len(stats_title)) / 2), stats_title, red)
            for i, line in enumerate(stat_lines):
                stdscr.addstr(int(height / 2 - 2 + i), int((width - len(line)) / 2), line)
            stdscr.addstr(int(height / 2 + 4), int((width - len(end_msg)) / 2), end_msg)
            stdscr.refresh()
            key = stdscr.getch()
            if key == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
                continue
            break
