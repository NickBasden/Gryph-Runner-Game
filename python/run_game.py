import json
import argparse
from datetime import datetime, timezone
from pathlib import Path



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
    data = load(args.profile)
    ui = GameUI(args.config, args.profile, data)
    if "last_room" in data:
        ui.engine.player.restore(data["last_room"], data["last_position"]["x"], data["last_position"]["y"])
        for tid in data.get("collected_treasure_ids", []):
            ui.engine.collect_treasure_by_id(tid)
    try:
        ui.run()
    finally:
        save(data["player_name"], ui.engine, data)



def save(pro, engine, data):
    path = Path(__file__).parent.parent / "assets" / f"{pro}.json"
    data["timestamp_last_played"] = datetime.now(timezone.utc).isoformat()
    x, y = engine.player.get_position()
    data["last_room"] = engine.player.get_room()
    data["last_position"] = {"x": x, "y": y}
    data["collected_treasure_ids"] = [t["id"] for t in engine.player.get_collected_treasures()]
    with open(path, "w") as f:
        json.dump(data, f, indent=2)


def load(pro):
    path = Path(__file__).parent.parent / "assets" / f"{pro}.json"
    if not path.exists():
        name = input("Enter player name: ").strip()
        return {
            "player_name": name,
            "games_played": 0,
            "max_treasure_collected": 0,
            "most_rooms_world_completed": 0,
            "timestamp_last_played": None,
        }
    with open(path, "r") as f:
        return json.load(f)

if __name__ == "__main__":
    main()
