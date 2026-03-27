import ctypes
from treasure_runner.bindings.bindings import lib, GameEngine as GameEnginePtr, Status, Direction
from treasure_runner.models.player import Player
from treasure_runner.models.exceptions import status_to_exception

class GameEngine:
    def __init__(self, config_path: str):
        self._eng = GameEnginePtr()
        result = lib.game_engine_create(config_path.encode('utf-8'), ctypes.byref(self._eng))

        if result != Status.OK:
            raise status_to_exception(result, f"Failed to create GameEngine: {result}")

        player_ptr = lib.game_engine_get_player(self._eng)
        if not player_ptr:
            raise RuntimeError("Failed to retrieve player")

        self._player = Player(player_ptr)

    @property
    def player(self) -> Player:
        return self._player

    def destroy(self) -> None:
        lib.game_engine_destroy(self._eng)

    def move_player(self, direction: Direction) -> None:
        result = lib.game_engine_move_player(self._eng, direction.value)

        if result != Status.OK:
            raise status_to_exception(result, f"move_player failed: {direction}")

    def render_current_room(self) -> str:
        out = ctypes.c_char_p()
        status = lib.game_engine_render_current_room(self._eng, ctypes.byref(out))
        if status != Status.OK:
            raise RuntimeError(f"Failed to render current room: {status}")
        if out.value is None:
            return ""
        py_str = out.value.decode("utf-8")
        lib.game_engine_free_string(ctypes.cast(out, ctypes.c_void_p))
        return py_str

    def get_room_count(self) -> int:
        count = ctypes.c_int()
        result = lib.game_engine_get_room_count(self._eng, ctypes.byref(count))
        if result != Status.OK:
            raise status_to_exception(result, f"Failed to get room count: {result}")
        return count.value

    def get_room_dimensions(self) -> tuple[int, int]:
        width = ctypes.c_int()
        height = ctypes.c_int()
        result = lib.game_engine_get_room_dimensions(self._eng, ctypes.byref(width), ctypes.byref(height))
        if result != Status.OK:
            raise status_to_exception(result, f"Failed to get room dimensions: {result}")
        return (width.value, height.value)

    def get_room_ids(self) -> list[int]:
        count = ctypes.c_int()
        ids_ptr = ctypes.POINTER(ctypes.c_int)()
        status = lib.game_engine_get_room_ids(
            self._eng,
            ctypes.byref(ids_ptr),
            ctypes.byref(count),
        )
        if status != Status.OK:
            raise status_to_exception(status, f"Failed to get room ids: {status}")
        if not ids_ptr:
            return []
        res_list = [ids_ptr[i] for i in range(count.value)]
        lib.game_engine_free_string(ctypes.cast(ids_ptr, ctypes.c_void_p))
        return res_list

    def use_portal(self) -> None:
        result = lib.game_engine_use_portal(self._eng)
        if result != Status.OK:
            raise status_to_exception(result, "use_portal failed")

    def reset(self) -> None:
        result = lib.game_engine_reset(self._eng)
        if result != Status.OK:
            raise status_to_exception(result, f"Failed to reset: {result}")
# gets the total ammount of treasures
    def get_total_treasure_count(self) -> int:
        count = ctypes.c_int()
        result = lib.game_engine_total_treasures(self._eng, ctypes.byref(count))
        if result != Status.OK:
            raise status_to_exception(result, "get_total_treasure_count failed")
        return count.value
# pick up treasure 
    def collect_treasure_by_id(self, treasure_id: int) -> None:
        result = lib.game_engine_collect_treasure_by_id(self._eng, treasure_id)
        if result != Status.OK:
            raise status_to_exception(result, f"Failed to collect treasure {treasure_id}")

    def undo_move(self) -> None:
        result = lib.game_engine_undo_move(self._eng)
        if result != Status.OK:
            raise status_to_exception(result, "undo_move failed")
# allows charset to be updtaed instead of hardcode
    def get_charset(self) -> dict:
        wall = ctypes.c_char()
        floor_ch = ctypes.c_char()
        player = ctypes.c_char()
        pushable = ctypes.c_char()
        treasure = ctypes.c_char()
        portal = ctypes.c_char()
        result = lib.game_engine_get_charset(
            self._eng,
            ctypes.byref(wall),
            ctypes.byref(floor_ch),
            ctypes.byref(player),
            ctypes.byref(pushable),
            ctypes.byref(treasure),
            ctypes.byref(portal),
        )
        if result != Status.OK:
            raise RuntimeError("Failed to get charset")
        return {
            'wall': wall.value.decode(),
            'floor': floor_ch.value.decode(),
            'player': player.value.decode(),
            'pushable': pushable.value.decode(),
            'treasure': treasure.value.decode(),
            'portal': portal.value.decode(),
        }

    def room_reset(self) -> None:
        result = lib.game_engine_room_reset(self._eng)
        if result != Status.OK:
            raise status_to_exception(result, "room_reset failed")
