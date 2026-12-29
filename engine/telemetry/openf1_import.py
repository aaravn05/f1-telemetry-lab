import urllib.request
import json
import csv
from datetime import datetime, timedelta

SESSION_KEY = 9928
DRIVER_NUMBER = 1
LAP_INDEX = 10  # zero-indexed -> lap 11


def fetch_json(url):
    with urllib.request.urlopen(url) as response:
        return json.load(response)


# 1. Get lap window
laps = fetch_json(
    f"https://api.openf1.org/v1/laps?session_key={SESSION_KEY}&driver_number={DRIVER_NUMBER}"
)
lap = laps[LAP_INDEX]
start = datetime.fromisoformat(lap["date_start"])
end = start + timedelta(seconds=lap["lap_duration"])
print(f"Lap {lap['lap_number']} | {lap['lap_duration']}s | {start} -> {end}")

# 2. Fetch car telemetry and location data
car_data = fetch_json(
    f"https://api.openf1.org/v1/car_data?session_key={SESSION_KEY}&driver_number={DRIVER_NUMBER}"
)
position_data = fetch_json(
    f"https://api.openf1.org/v1/location?session_key={SESSION_KEY}&driver_number={DRIVER_NUMBER}"
)

# 3. Filter both to Lap 11 and store parsed timestamps
lap_data = []
for sample in car_data:
    t = datetime.fromisoformat(sample["date"])
    if start <= t <= end:
        sample["dt"] = t
        lap_data.append(sample)

lap_positions = []
for pos in position_data:
    t = datetime.fromisoformat(pos["date"])
    if start <= t <= end:
        pos["dt"] = t
        lap_positions.append(pos)

print(f"Telemetry samples: {len(lap_data)} | Position samples: {len(lap_positions)}")

# 4. Match each car sample to the nearest timestamped (x, y)
for sample in lap_data:
    nearest = min(
        lap_positions,
        key=lambda pos: abs((pos["dt"] - sample["dt"]).total_seconds()),
    )
    sample["x"] = nearest["x"]
    sample["y"] = nearest["y"]

# 5. Export to CSV
output_file = "data/track_driver_lap.csv"
with open(output_file, "w", newline="") as file:
    writer = csv.writer(file)
    writer.writerow([
        "date", "speed", "throttle", "brake", "rpm", "gear", "drs", "x", "y"
    ])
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
        ])

print(f"Saved telemetry to {output_file}")