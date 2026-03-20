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
        h, w = stdscr.getmaxyx()
        min_h +=5
        
        if h < min_h  or w < min_w:
            stdscr.clear()
            try:
                stdscr.addstr(int(h / 2), max(0, int((w - 22) / 2)), "Terminal too small resize")

            except curses.error:
                pass
            stdscr.refresh()
            if stdscr.getch() == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
            return True
        return False

    def run(self):
        curses.wrapper(self._main)

    def _main(self, stdscr):
        curses.curs_set(0)
        stdscr.clear()
        self._splash(stdscr)

        while True:
            roomW, roomH = self.engine.get_room_dimensions()
            if self._check_resize(stdscr, roomH, roomW):
                continue
            room_str = self.engine.render_current_room()
            stdscr.clear()
            try:
                stdscr.addstr(0, 0, room_str)
            except curses.error:
                pass
            stdscr.refresh()

            # inputs
            put = stdscr.getch()
            if put == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
                continue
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
        statsTitle = "Stats"
        pname = f"Name: {self.profile.get('player_name', '')}"
        GP = f"Games played: {self.profile.get('games_played', 0)}"
        maxT = f"Max treasures collected: {self.profile.get('max_treasure_collected', 0)}"
        mostR = f"Most rooms completed: {self.profile.get('most_rooms_world_completed', 0)}"
        LP = f"Last played: {self.profile.get('timestamp_last_played', 'Now')}"
        end_msg = "Press any key to exit"
        min_w = max(len(maxT), len(LP)) + 2
        while True:
            if self._check_resize(stdscr, 10, min_w):
                continue
            height, width = stdscr.getmaxyx()
            stdscr.clear()
            stdscr.addstr(int(height / 2 - 3), int((width - len(statsTitle)) / 2), statsTitle, red)
            stdscr.addstr(int(height / 2 - 2), int((width - len(pname)) / 2), pname)
            stdscr.addstr(int(height / 2 - 1), int((width - len(GP)) / 2), GP)
            stdscr.addstr(int(height / 2), int((width - len(maxT)) / 2), maxT)
            stdscr.addstr(int(height / 2 + 1), int((width - len(mostR)) / 2), mostR)
            stdscr.addstr(int(height / 2 + 2), int((width - len(LP)) / 2), LP)
            stdscr.addstr(int(height / 2 + 4), int((width - len(end_msg)) / 2), end_msg)
            stdscr.refresh()
            key = stdscr.getch()
            if key == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
                continue
            break
