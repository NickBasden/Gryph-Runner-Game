import ctypes
from treasure_runner.bindings.bindings import lib, Treasure


class Player:
    def __init__(self, ptr):
        self._ptr = ptr

    def get_room(self) -> int:
        return lib.player_get_room(self._ptr)

    def get_position(self) -> tuple[int, int]:
        x = ctypes.c_int()
        y = ctypes.c_int()
        lib.player_get_position(self._ptr, ctypes.byref(x), ctypes.byref(y))
        return (x.value, y.value)

    def get_collected_count(self) -> int:
        return lib.player_get_collected_count(self._ptr)

    def has_collected_treasure(self, treasure_id: int) -> bool:
        return lib.player_has_collected_treasure(self._ptr, treasure_id)
#Used dictionary from https://docs.python.org/3/tutorial/datastructures.html
    def restore(self, room_id: int, x: int, y: int) -> None:
        lib.player_reset_to_start(self._ptr, room_id, x, y)

    def get_collected_treasures(self) -> list[dict]:
        count = ctypes.c_int()
        treasures_ptr = lib.player_get_collected_treasures(self._ptr, ctypes.byref(count))
        treasures_list = []
        if not treasures_ptr:
            return treasures_list

        for i in range(count.value):
            treasure = treasures_ptr[i].contents
            name = treasure.name.decode("utf-8") if treasure.name else ""
            treasures_list.append(
                {
                    "id": treasure.id,
                    "name": name,
                    "starting_room_id": treasure.starting_room_id,
                    "initial_x": treasure.initial_x,
                    "initial_y": treasure.initial_y,
                    "x": treasure.x,
                    "y": treasure.y,
                    "collected": bool(treasure.collected),
                }
            )
        return treasures_list
