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
    ui = GameUI(args.config, args.profile)
    load(args.profile,ui.engine)
    try:
        ui.run()
    finally:
        save(args.profile, ui.engine)



def save(pro, engine):
    path = Path(__file__).parent.parent / "assets" / f"{pro}.json"

    if path.exists():
        with open(path, "r") as f:
            data = json.load(f)
    else:
        data = {"profile": pro, "runs": []}

    player = engine.player
    x, y = player.get_position()

    run = {
        "timestamp": datetime.now(timezone.utc).isoformat(),
        "room": player.get_room(),
        "position": {"x": x, "y": y},
        "collected_count": player.get_collected_count(),
        "collected_treasures": player.get_collected_treasures(),
    }

    data["runs"].append(run)

    with open(path, "w") as f:
        json.dump(data, f, indent=2)

def load(pro,engine):
    path = Path(__file__).parent.parent/"assets"/f"{pro}.json"
    if not path.exists():
        return "error"
    with open(path,"r") as f:
        data = json.load(f)
        runs =data.get("runs",[])
        if not runs:
            return
        last = runs[-1]
        engine.player.restore(last["room"], last["position"]["x"], last["position"]["y"])
        for t in last.get("collected_treasures", []):
            engine.collect_treasure_by_id(t["id"])

if __name__ == "__main__":
    main()
