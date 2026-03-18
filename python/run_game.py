import os
import json
import argparse
from datetime import datetime, timezone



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
    config_path = os.path.abspath(args.config)
    profile_path = os.path.abspath(args.profile)

    if not os.path.exists(profile_path):
        player_name = input("Enter player name: ").strip()
        profile_data = {"name": player_name}
        profile = {
            "player_name": player_name,
            "games_played": 0,
            "max_treasure_collected": 0,
            "most_rooms_world_completed": 0,
            "timestamp_last_played": None,
        }
        with open(profile_path, "w") as f:
            json.dump(profile,f)
    else: 
        with open(profile_path, "r") as f:
            profile = json.load(f)
          

    ui = GameUI(config_path, profile_path)
    ui.run()


if __name__ == "__main__":
    main()
