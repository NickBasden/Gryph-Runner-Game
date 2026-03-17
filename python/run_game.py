import os
import argparse
from treasure_runner.ui.game_ui import GameUI


def parse_args():
    parser = argparse.ArgumentParser(description="Treasure Runner game")
    parser.add_argument(
        "--config",
        required=True,
        help="Path to the .ini config file",
    )
    parser.add_argument(
        "--profile",
        required=True,
        help="Path to the profile file",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    config_path = os.path.abspath(args.config)
    profile_path = os.path.abspath(args.profile)
    ui = GameUI(config_path, profile_path)
    ui.run()


if __name__ == "__main__":
    main()
