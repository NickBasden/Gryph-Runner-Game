import json
import argparse
from datetime import datetime, timezone
from pathlib import Path


# for json load and dump https://docs.python.org/3/library/json.html
from treasure_runner.ui.game_ui import GameUI

def parse_args():
    parser = argparse.ArgumentParser(description="Treasure Runner game")
    parser.add_argument(
        "--config",
        required=True,
        
    )
    parser.add_argument(
        "--profile",
        required=True,
       
    )
    return parser.parse_args()


def main():
    args = parse_args()
    profile_path = Path(args.profile)
    is_new = not profile_path.exists()
    data = load(args.profile)
    if is_new:
        save_path = profile_path.parent / f"{data['player_name']}.json"
    else:
        save_path = profile_path
    ui = GameUI(args.config, str(save_path), data)
    if "last_room" in data:
        ui.engine.player.restore(data["last_room"], data["last_position"]["x"], data["last_position"]["y"])
        for tid in data.get("collected_treasure_ids", []):
            ui.engine.collect_treasure_by_id(tid)
    try:
        ui.run()
    finally:
        save(str(save_path), ui.engine, data)



def save(pro, engine, data):
    path = Path(pro)
    path.parent.mkdir(parents=True, exist_ok=True)
    data["timestamp_last_played"] = datetime.now(timezone.utc).isoformat()
    x, y = engine.player.get_position()
    data["last_room"] = engine.player.get_room()
    data["last_position"] = {"x": x, "y": y}
    data["collected_treasure_ids"] = [t["id"] for t in engine.player.get_collected_treasures()]
    with open(path, "w") as f:
        json.dump(data, f, indent=2)


def load(pro):
    path = Path(pro)
    if not path.exists():
        name = input("Enter player name: ")
        return {
            "player_name": name,
            "games_played": 0,
            "max_treasure_collected": 0,
            "most_rooms_world_completed": 0,
            "timestamp_last_played": None,
        }
    with open(path, "r") as f:
        return json.load(f)

def room_reset(self) -> None:
    result = lib.game_engine_room_reset(self._eng)
    if result != Status.OK:
        raise status_to_exception(result, "room_reset failed")


if __name__ == "__main__":
    main()
