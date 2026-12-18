import urllib.request
import json
import csv
from datetime import datetime, timedelta

SESSION_KEY = 9586
DRIVER_NUMBER = 1
LAP_INDEX = 10  # zero-indexed -> lap 11

# Get lap information
laps_url = (
    f"https://api.openf1.org/v1/laps?"
    f"session_key={SESSION_KEY}&driver_number={DRIVER_NUMBER}"
)

with urllib.request.urlopen(laps_url) as response:
    laps = json.load(response)

lap = laps[LAP_INDEX]

start = datetime.fromisoformat(lap["date_start"])
end = start + timedelta(seconds=lap["lap_duration"])

print(
    f"Lap {lap['lap_number']} | "
    f"{lap['lap_duration']}s | "
    f"{start} -> {end}"
)

# Get all car telemetry for the session
car_url = (
    f"https://api.openf1.org/v1/car_data?"
    f"session_key={SESSION_KEY}&driver_number={DRIVER_NUMBER}"
)

with urllib.request.urlopen(car_url) as response:
    car_data = json.load(response)

# Keep only samples belonging to the selected lap
lap_data = []

for sample in car_data:
    sample_time = datetime.fromisoformat(sample["date"])

    if start <= sample_time <= end:
        lap_data.append(sample)

print("Telemetry samples:", len(lap_data))

# Export only what the C++ side currently cares about
output_file = "data/monza_ver_lap11.csv"

with open(output_file, "w", newline="") as file:
    writer = csv.writer(file)

    writer.writerow([
        "date",
        "speed",
        "throttle",
        "brake",
        "rpm",
        "gear",
        "drs"
    ])

    for sample in lap_data:
        writer.writerow([
            sample["date"],
            sample["speed"],
            sample["throttle"],
            sample["brake"],
            sample["rpm"],
            sample["n_gear"],
            sample["drs"]
        ])

print(f"Saved telemetry to {output_file}")