import curses
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction
from treasure_runner.models.exceptions import ImpassableError, NoPortalError

_KEY_DIRECTION = {
    curses.KEY_UP: Direction.NORTH,
    ord('w'): Direction.NORTH,
    curses.KEY_DOWN: Direction.SOUTH,
    ord('s'): Direction.SOUTH,
    curses.KEY_LEFT: Direction.WEST,
    ord('a'): Direction.WEST,
    curses.KEY_RIGHT: Direction.EAST,
    ord('d'): Direction.EAST,
}

class GameUI:
    def __init__(self, config_path, profile_path, profile=None):
        self.config_path = config_path
        self.profile_path = profile_path
        self.engine = GameEngine(config_path)
        if profile is None:
            self.profile = {}
        else:
            self.profile = profile
        self.message = ""
        chars = self.engine.get_charset()
        self._legend = [
            "Game Elements",
            f"{chars['player']} -player",
            f"{chars['wall']} -wall",
            f"{chars['treasure']} -treasure",
            f"{chars['floor']} -floor",
            f"{chars['pushable']} -rock",
            f"{chars['portal']} -portal",
        ]

    def _check_resize(self, stdscr, min_h, min_w):
        term_h, term_w = stdscr.getmaxyx()
        if term_h < min_h + 7 or term_w < min_w:
            stdscr.clear()
            try:
                stdscr.addstr(int(term_h / 2), max(0, int((term_w - 20) / 2)), "Terminal too small resize")
            except curses.error:
                pass
            stdscr.refresh()
            if stdscr.getch() == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
            return True
        return False

    def _handle_portal_key(self):
        try:
            self.engine.use_portal()
            self.message = "You entered the portal!"
            rooms_done = self.profile.get("most_rooms_world_completed", 0) + 1
            self.profile["most_rooms_world_completed"] = rooms_done
        except NoPortalError:
            self.message = "No portal here!"

    def _handle_move(self, stdscr, direction):
        prev_count = self.engine.player.get_collected_count()
        try:
            self.engine.move_player(direction)
            if self.engine.player.get_collected_count() > prev_count:
                treasures = self.engine.player.get_collected_treasures()
                self.message = f"You picked up {treasures[-1]['name']}!"
                if self.engine.player.get_collected_count() == self.engine.get_total_treasure_count():
                    self._win(stdscr)
                    return True
            else:
                self.message = ""
        except ImpassableError:
            self.message = "You hit a wall!"
        return False

    def _handle_undo(self):
        try:
            self.engine.undo_move()
            self.message = "Move undone!"
        except Exception:
            self.message = "Nothing to undo!"

    def _handle_room_reset(self):
        try:
            self.engine.room_reset()
            self.message = "Room reset!"
        except Exception:
            self.message = "Could not reset room!"

    def _handle_input(self, stdscr, put):
        direction = _KEY_DIRECTION.get(put)
        if direction is not None:
            return self._handle_move(stdscr, direction)
        if put == curses.KEY_RESIZE:
            curses.resize_term(*stdscr.getmaxyx())
        elif put == ord('>'):
            self._handle_portal_key()
        elif put == ord('r'):
            self.engine.reset()
        elif put == ord('q'):
            self._final(stdscr)
            return True
        elif put == ord('u'):
            self._handle_undo()
        elif put == ord('R'):
            self._handle_room_reset()
        return False

    def run(self):
        curses.wrapper(self._main)

    def _main(self, stdscr):
        curses.curs_set(0)
        stdscr.clear()
        self._splash(stdscr)

        while True:
            room_w, room_h = self.engine.get_room_dimensions()
            if self._check_resize(stdscr, room_h + 7, room_w):
                continue
            room_str = self.engine.render_current_room()
            stdscr.clear()
            try:
                stdscr.addstr(5, 0, room_str)
            except curses.error:
                pass
            self._draw(stdscr, room_w, room_h)
            stdscr.refresh()
            if self._handle_input(stdscr, stdscr.getch()):
                break
#To do list:
 #players can reset the current room to its initial state returning all pushables and treasures to
#their original positions within that room while preserving the state of all other rooms and the player’s overall
#treasure count from other rooms. This allows players to recover from mistakes without restarting the entire
#game.
#also need to add undo to ui and add more tests for everything
    def _splash(self, stdscr):
        curses.start_color()
        curses.init_pair(1, curses.COLOR_RED, curses.COLOR_BLACK)
        red = curses.color_pair(1)
        hint = "Use the arrow keys or WASD to move, q to quit"
        lines = [
            ("Gryphon Run", -1),
            (hint, 0),
            ("Press r to reset", 1),
            ("press > to move through portal", 2),
            ("Press any key to start", 4),
        ]
        while True:
            height, width = stdscr.getmaxyx()
            stdscr.clear()
            stdscr.bkgd(' ', curses.color_pair(1))
            if self._check_resize(stdscr, 10, len(hint)):
                continue
            for text, offset in lines:
                stdscr.addstr(int(height / 2 + offset), int((width - len(text)) / 2), text, red)
            stdscr.refresh()
            key = stdscr.getch()
            if key == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
                continue
            break

    def _update_profile(self):
        collected = self.engine.player.get_collected_count()
        self.profile["games_played"] = self.profile.get("games_played", 0) + 1
        if collected > self.profile.get("max_treasure_collected", 0):
            self.profile["max_treasure_collected"] = collected

    def _win(self, stdscr):
        self._update_profile()
        curses.start_color()
        curses.init_pair(2, curses.COLOR_YELLOW, curses.COLOR_BLACK)
        yellow = curses.color_pair(2)
        total = self.engine.get_total_treasure_count()
        lines = [
            "*** YOU WIN! ***",
            f"All {total} treasures collected!",
            "Press any key to exit",
        ]
        while True:
            if self._check_resize(stdscr, 10, max(len(l) for l in lines)):
                continue
            height, width = stdscr.getmaxyx()
            stdscr.clear()
            for i, line in enumerate(lines):
                stdscr.addstr(int(height / 2 - 1 + i), int((width - len(line)) / 2), line, yellow)
            stdscr.refresh()
            key = stdscr.getch()
            if key == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
                continue
            break

    def _final(self, stdscr):
        self._update_profile()
        curses.start_color()
        curses.init_pair(1, curses.COLOR_RED, curses.COLOR_BLACK)
        red = curses.color_pair(1)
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
            stdscr.addstr(int(height / 2 - 3), int((width - len("Stats")) / 2), "Stats", red)
            for i, line in enumerate(stat_lines):#https://www.w3schools.com/python/ref_func_enumerate.asp
                stdscr.addstr(int(height / 2 - 2 + i), int((width - len(line)) / 2), line)
            stdscr.addstr(int(height / 2 + 4), int((width - 21) / 2), "Press any key to exit")
            stdscr.refresh()
            key = stdscr.getch()
            if key == curses.KEY_RESIZE:
                curses.resize_term(*stdscr.getmaxyx())
                continue
            break

    def _draw(self, stdscr, room_w, room_h):
        side_x = room_w + 4
        try:
            stdscr.addstr(0, 3, self.message)
            stdscr.addstr(1, 3, f"Room: {self.engine.player.get_room()}")
            stdscr.addstr(2, 3, f"Name: {self.profile.get('player_name', '')}")
            stdscr.addstr(4, 0, "-" * (room_w + 1))
            for row in range(1, room_h + 7):
                stdscr.addstr(row, room_w, "|")
            stdscr.addstr(room_h + 4, 0, "-" * (room_w + 1))
            stdscr.addstr(room_h + 5, 2, f"Treasure: {self.engine.player.get_collected_count()}/{self.engine.get_total_treasure_count()}  |  Total Rooms: {self.engine.get_room_count()}")
            stdscr.addstr(room_h + 6, 2, "Game Controls:")
            stdscr.addstr(room_h + 7, 2, "WASD OR ARROWS TO MOVE")
            stdscr.addstr(room_h + 8, 2, "q TO QUIT OR r TO RESET")
            stdscr.addstr(room_h + 9, 2, "> TO MOVE THROUGH FLOOR PORTAL")
            stdscr.addstr(room_h + 12, 2, "Gryphon Gold Rush :nbasden@uoguelph.ca")
            stdscr.addstr(room_h + 10,2, "press u to undo the last move")
            stdscr.addstr(room_h + 11,2,"press R to reset the the whole room ")
        except curses.error:
            pass
        for i, line in enumerate(self._legend):
            try:
                stdscr.addstr(1 + i, side_x, line)
            except curses.error:
                pass
                