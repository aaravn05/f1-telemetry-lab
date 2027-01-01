import argparse
import csv
import json
import os
import subprocess
import sys
import urllib.parse
import urllib.request
from datetime import datetime, timedelta

SESSION_KEY = 9939
DRIVER_NUMBER = 1
LAP_INDEX = 10  # zero-indexed -> lap 11


def fetch_json(url: str):
    """Fetch and decode JSON from an OpenF1 endpoint."""
    with urllib.request.urlopen(url) as response:
        return json.load(response)


def resolve_session_and_driver(args):
    """Resolve session metadata and driver metadata from OpenF1."""
    if args.year and args.circuit:
        sess_type = urllib.parse.quote(args.session)
        sessions = fetch_json(
            f"https://api.openf1.org/v1/sessions?year={args.year}&session_name={sess_type}"
        )
        aliases = {"great britain": "united kingdom", "uk": "united kingdom", "usa": "united states"}
        target = aliases.get(args.circuit.strip().lower(), args.circuit.strip().lower())
        matches = [
            s for s in sessions
            if target in (
                (s.get("country_name") or "").lower(),
                (s.get("circuit_short_name") or "").lower(),
                (s.get("location") or "").lower(),
            )
        ]
        if not matches:
            available = ", ".join(
                f"{s.get('circuit_short_name')} ({s.get('country_name')})" for s in sessions
            )
            raise SystemExit(f"No OpenF1 session found for '{args.circuit}' in {args.year}. Available: {available}")
        session_info = matches[-1]
        session_key = session_info["session_key"]
    else:
        session_key = args.session_key
        sessions = fetch_json(f"https://api.openf1.org/v1/sessions?session_key={session_key}")
        session_info = sessions[0] if sessions else {}

    if args.driver:
        acronym = urllib.parse.quote(args.driver.upper())
        drivers = fetch_json(
            f"https://api.openf1.org/v1/drivers?session_key={session_key}&name_acronym={acronym}"
        )
        if not drivers:
            raise SystemExit(f"Driver {args.driver} not found in session {session_key}")
        driver_info = drivers[0]
        driver_number = driver_info["driver_number"]
    else:
        driver_number = args.driver_number
        drivers = fetch_json(
            f"https://api.openf1.org/v1/drivers?session_key={session_key}&driver_number={driver_number}"
        )
        driver_info = drivers[0] if drivers else {}

    return session_key, driver_number, session_info, driver_info


def interpolate_position(dt: datetime, positions: list[dict]) -> tuple[int, int, int]:
    """Linearly interpolate (x, y, z) between bracketing location samples."""
    if not positions:
        return 0, 0, 0
    if dt <= positions[0]["dt"]:
        p = positions[0]
        return p["x"], p["y"], p["z"]
    if dt >= positions[-1]["dt"]:
        p = positions[-1]
        return p["x"], p["y"], p["z"]

    for idx in range(len(positions) - 1):
        p0, p1 = positions[idx], positions[idx + 1]
        if p0["dt"] <= dt <= p1["dt"]:
            span = (p1["dt"] - p0["dt"]).total_seconds()
            alpha = ((dt - p0["dt"]).total_seconds() / span) if span > 0 else 0.0
            return (
                int(round(p0["x"] + (p1["x"] - p0["x"]) * alpha)),
                int(round(p0["y"] + (p1["y"] - p0["y"]) * alpha)),
                int(round(p0["z"] + (p1["z"] - p0["z"]) * alpha)),
            )

    p = positions[-1]
    return p["x"], p["y"], p["z"]


def main():
    parser = argparse.ArgumentParser(description="Fetch F1 lap telemetry and metadata from OpenF1.")
    parser.add_argument("--session-key", type=int, default=SESSION_KEY)
    parser.add_argument("--driver-number", type=int, default=DRIVER_NUMBER)
    parser.add_argument("--year", type=int, help="Season year (used with --circuit)")
    parser.add_argument("--circuit", type=str, help="Country name matching OpenF1 (e.g. Belgium, Hungary, Italy)")
    parser.add_argument("--session", type=str, default="Race", help="Session name (default: Race)")
    parser.add_argument("--driver", type=str, help="3-letter driver acronym (e.g. VER, LEC)")
    parser.add_argument("--lap", type=int, help="1-indexed lap number (overrides LAP_INDEX)")
    args = parser.parse_args()

    session_key, driver_number, session_info, driver_info = resolve_session_and_driver(args)

    # 1. Get lap window
    laps = fetch_json(
        f"https://api.openf1.org/v1/laps?session_key={session_key}&driver_number={driver_number}"
    )
    if args.lap is not None:
        lap = next((item for item in laps if item.get("lap_number") == args.lap), None)
        if lap is None:
            raise SystemExit(f"Lap {args.lap} not found for driver {driver_number} in session {session_key}")
    else:
        lap = laps[LAP_INDEX]

    start = datetime.fromisoformat(lap["date_start"])
    duration = lap.get("lap_duration") or 0
    end = start + timedelta(seconds=duration)
    lap_num = lap["lap_number"]
    print(f"Lap {lap_num} | {duration}s | {start} -> {end}")

    # 2. Fetch car telemetry and location data (windowed with +/- 2s buffer for clean edge interpolation)
    q_start = urllib.parse.quote((start - timedelta(seconds=2)).isoformat())
    q_end = urllib.parse.quote((end + timedelta(seconds=2)).isoformat())
    car_data = fetch_json(
        f"https://api.openf1.org/v1/car_data?session_key={session_key}&driver_number={driver_number}&date>={q_start}&date<={q_end}"
    )
    position_data = fetch_json(
        f"https://api.openf1.org/v1/location?session_key={session_key}&driver_number={driver_number}&date>={q_start}&date<={q_end}"
    )

    # 3. Filter car samples to lap window and parse timestamps
    lap_data = []
    for sample in car_data:
        t = datetime.fromisoformat(sample["date"])
        if start <= t <= end:
            sample["dt"] = t
            lap_data.append(sample)

    lap_positions = []
    for pos in position_data:
        pos["dt"] = datetime.fromisoformat(pos["date"])
        lap_positions.append(pos)
    lap_positions.sort(key=lambda p: p["dt"])

    print(f"Telemetry samples: {len(lap_data)} | Position samples: {len(lap_positions)}")

    # 4. Linearly interpolate (x, y, z) per telemetry timestamp
    for sample in lap_data:
        sample["x"], sample["y"], sample["z"] = interpolate_position(sample["dt"], lap_positions)

    # 5. Export per-sample telemetry CSV
    output_file = "data/track_driver_lap.csv"
    with open(output_file, "w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["date", "speed", "throttle", "brake", "rpm", "gear", "drs", "x", "y", "z"])
        for sample in lap_data:
            writer.writerow([
                sample["date"],
                sample["speed"],
                sample["throttle"],
                sample["brake"],
                sample["rpm"],
                sample["n_gear"],
                sample["drs"],
                sample["x"],
                sample["y"],
                sample["z"],
            ])
    print(f"Saved telemetry to {output_file}")

    # 6. Fetch weather + stint and export static lap metadata CSV
    weather_list = fetch_json(f"https://api.openf1.org/v1/weather?session_key={session_key}")
    w = (
        min(weather_list, key=lambda r: abs((datetime.fromisoformat(r["date"]) - start).total_seconds()))
        if weather_list
        else {}
    )

    stints = fetch_json(
        f"https://api.openf1.org/v1/stints?session_key={session_key}&driver_number={driver_number}"
    )
    stint = next(
        (s for s in stints if (s.get("lap_start") or 0) <= lap_num <= (s.get("lap_end") or lap_num)),
        {},
    )
    lap_start = stint.get("lap_start") or lap_num
    tyre_age = (stint.get("tyre_age_at_start") or 0) + (lap_num - lap_start)

    meta_file = "data/session_meta.csv"
    with open(meta_file, "w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow([
            "year", "circuit", "driver", "lap_number", "compound", "tyre_age",
            "air_temp", "track_temp", "humidity", "pressure",
            "rainfall", "wind_speed", "wind_direction",
        ])
        writer.writerow([
            session_info.get("year") or 0,
            session_info.get("country_name") or "",
            driver_info.get("name_acronym") or "",
            lap_num,
            stint.get("compound") or "UNKNOWN",
            tyre_age,
            w.get("air_temperature") or 0,
            w.get("track_temperature") or 0,
            w.get("humidity") or 0,
            w.get("pressure") or 0,
            w.get("rainfall") or 0,
            w.get("wind_speed") or 0,
            w.get("wind_direction") or 0,
        ])
    print(f"Saved metadata to {meta_file}")

    # 7. Export ML strategy predictions for the exact same OpenF1 session
    strategy_script = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "ml", "openf1_strategy.py")
    strategy_script = os.path.normpath(strategy_script)
    try:
        sys.path.insert(0, os.path.dirname(strategy_script))
        from openf1_strategy import export_openf1_strategy

        count = export_openf1_strategy(session_key)
        print(f"Saved {count} ML strategy predictions to data/strategy_predictions.csv")
    except ImportError:
        venv_py = os.path.join(os.getcwd(), ".venv", "bin", "python")
        if os.path.exists(venv_py):
            subprocess.run([venv_py, strategy_script, "--session-key", str(session_key)], check=True)
        else:
            print("Warning: pandas/scikit-learn not found; skipping data/strategy_predictions.csv update.")


if __name__ == "__main__":
    main()
