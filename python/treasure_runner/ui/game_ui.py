import curses
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction

class Ui:
    def __init__(self,config_path, profile_path):
        self.config_path = config_path
        self.profile_path = profile_path
        self.engine = GameEngine(config_path)

        def run(seld):
            curses.wrapper(self._main)

        def _main(self,stdscr):
            curses.curs_set(0) #hides cureses
            stdscr.clear()

            while True:
                room_str = self.engine.render_current_room()
                stdscr.clear()
                stdscr.addstr(0,0,room_str)
                stdscr.refresh()


            #inputs
            
            put = stdscr.getch()
            if put == curses.KEY_UP:
                self.engine.move_player(Direction.NORTH)
            elif put == curses.KEY_DOWN:
                self.engine.move_player(Direction.SOUTH)
            elif put == curses.KEY_LEFT:
                self.engine.move_player(Direction.WEST)
            elif put == curses.KEY_RIGHT:
                self.engine.move_player(Direction.EAST)
            elif key == ord('q'):
                break
            else
