import curses
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction

class GameUI:
    def __init__(self,config_path, profile_path):
        self.config_path = config_path
        self.profile_path = profile_path
        self.engine = GameEngine(config_path)

    def run(self):
        curses.wrapper(self._main)

    def _main(self, stdscr):
            curses.curs_set(0) #hides cureses
            stdscr.clear()
            self._splash(stdscr)
            while True:
                room_str = self.engine.render_current_room()
                stdscr.clear()
                stdscr.addstr(0,0,room_str)
                stdscr.refresh()
                
                
            

                #inputs
                put = stdscr.getch()
                if put in (curses.KEY_UP, ord('w')):
                    self.engine.move_player(Direction.NORTH)
                elif put in (curses.KEY_DOWN, ord('s')):
                    self.engine.move_player(Direction.SOUTH)
                elif put in (curses.KEY_LEFT, ord('a')):
                    self.engine.move_player(Direction.WEST)
                elif put in (curses.KEY_RIGHT, ord('d')):
                    self.engine.move_player(Direction.EAST)
                elif put == ord('>'):#cant add yet come back to it
                    pass
                elif put == ord('r'):
                    self.engine.reset()
                elif put == ord('q'):
                    break

    def _splash(self, stdscr):
        stdscr.clear()
        curses.start_color()
        curses.init_pair(1, curses.COLOR_RED, curses.COLOR_BLACK)
        red = curses.color_pair(1)
        height, width = stdscr.getmaxyx()
        title = "Gryphon Run"
        hint = "Use the arrow keys or WASD to move, q to quit"
        start_Msg = "Press any key to start"
        resetMSg = "Press r to reset"
        portal = "press > to move through portal"
        stdscr.addstr(height // 2 - 1, (width - len(title)) // 2, title, red)
        stdscr.addstr(height // 2, (width - len(hint)) // 2, hint, red)
        stdscr.addstr(height // 2 + 1, (width - len(resetMSg)) // 2, resetMSg, red)
        stdscr.addstr(height // 2 + 2, (width - len(portal)) // 2, portal, red)
        stdscr.addstr(height // 2 + 4, (width - len(start_Msg)) // 2, start_Msg, red)
        stdscr.refresh()
        stdscr.getch()
