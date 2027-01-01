"""Generate ML strategy predictions directly from OpenF1 session data."""

import argparse
import json
import os
import pickle
import sys
import urllib.request

import numpy as np
import pandas as pd
from sklearn.base import clone
from sklearn.compose import ColumnTransformer
from sklearn.metrics import roc_auc_score
from sklearn.model_selection import GroupKFold
from sklearn.neural_network import MLPClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import OneHotEncoder, StandardScaler

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from export_strategy import add_bayesian_features

MODEL_PATH = "ml/models/pit_classifier.pkl"
MASTER_PATH = "data/f1_master_stints.csv"

NUM_COLS = [
    "TyreLife", "StintLapIndex", "StartingTyreAge", "CircuitMedianPace",
    "CurrentDegradation", "PrevLap_Deg", "Current_Rolling3Lap_Deg", "SmoothDegRate",
    "Bayes_Future_Expected", "Bayes_Deg_Slope",
]
CAT_COLS = ["Compound", "Circuit"]

CIRCUIT_TO_MODEL = {
    "United Kingdom": "Great Britain",
}


def fetch_json(url: str):
    """Fetch and decode JSON from an OpenF1 endpoint."""
    with urllib.request.urlopen(url) as response:
        return json.load(response)


def load_or_train_model(model_path: str = MODEL_PATH, master_path: str = MASTER_PATH):
    """Load cached MLPClassifier pipeline or train it once from f1_master_stints.csv."""
    if os.path.exists(model_path):
        with open(model_path, "rb") as fh:
            return pickle.load(fh)

    df = pd.read_csv(master_path).sort_values(["GroupStintID", "LapNumber"]).reset_index(drop=True)
    df = add_bayesian_features(df)
    df_clf = df.dropna(subset=["Future2Lap_Mean_Deg", "Rolling3Lap_Mean_Deg"]).copy()
    df_clf["Current_Rolling3Lap_Deg"] = (
        df_clf["CurrentDegradation"] + df_clf["PrevLap_Deg"] + df_clf["Prev2Lap_Deg"]
    ) / 3.0

    train_df = df_clf[df_clf["Year"].isin([2022, 2023, 2024])].copy()
    pre = ColumnTransformer([
        ("num", StandardScaler(), NUM_COLS),
        ("cat", OneHotEncoder(drop="first", sparse_output=False, handle_unknown="ignore"), CAT_COLS),
    ])

    x_train = train_df[NUM_COLS + CAT_COLS]
    y_train = train_df["PitWindowOptimal"].values
    groups_train = train_df["GroupStintID"].values

    gkf = GroupKFold(n_splits=5)
    best_alpha, best_auc = 2.0, -1.0
    for alpha in [0.5, 1.0, 2.0, 5.0]:
        aucs = []
        for tr_idx, va_idx in gkf.split(x_train, y_train, groups_train):
            pipe = make_pipeline(
                clone(pre),
                MLPClassifier(hidden_layer_sizes=(64, 32), activation="relu", alpha=alpha, max_iter=400, random_state=42),
            )
            pipe.fit(x_train.iloc[tr_idx], y_train[tr_idx])
            aucs.append(roc_auc_score(y_train[va_idx], pipe.predict_proba(x_train.iloc[va_idx])[:, 1]))
        mean_auc = float(np.mean(aucs))
        if mean_auc > best_auc:
            best_auc = mean_auc
            best_alpha = alpha

    final_pipe = make_pipeline(
        clone(pre),
        MLPClassifier(hidden_layer_sizes=(64, 32), activation="relu", alpha=best_alpha, max_iter=400, random_state=42),
    )
    final_pipe.fit(x_train, y_train)

    os.makedirs(os.path.dirname(model_path), exist_ok=True)
    with open(model_path, "wb") as fh:
        pickle.dump(final_pipe, fh)
    return final_pipe


def build_openf1_stints(session_key: int) -> pd.DataFrame:
    """Build causal stint degradation features for all drivers in an OpenF1 session."""
    sessions = fetch_json(f"https://api.openf1.org/v1/sessions?session_key={session_key}")
    session_info = sessions[0] if sessions else {}
    year = int(session_info.get("year") or 0)
    country = session_info.get("country_name") or ""

    drivers = fetch_json(f"https://api.openf1.org/v1/drivers?session_key={session_key}")
    driver_map = {d["driver_number"]: (d.get("name_acronym") or str(d["driver_number"])) for d in drivers}

    laps_raw = fetch_json(f"https://api.openf1.org/v1/laps?session_key={session_key}")
    stints_raw = fetch_json(f"https://api.openf1.org/v1/stints?session_key={session_key}")

    total_laps = max((int(l.get("lap_number") or 0) for l in laps_raw), default=0)

    # Index stints by driver for fast lookup
    stints_by_drv: dict[int, list[dict]] = {}
    for s in stints_raw:
        stints_by_drv.setdefault(s["driver_number"], []).append(s)

    valid_durations = [
        float(l["lap_duration"])
        for l in laps_raw
        if (l.get("lap_number") or 0) > 1
        and not l.get("is_pit_out_lap")
        and l.get("lap_duration") is not None
        and float(l["lap_duration"]) > 0
    ]
    if not valid_durations:
        return pd.DataFrame()

    raw_median = float(np.median(valid_durations))
    quick_durations = [d for d in valid_durations if d <= raw_median * 1.07]
    circuit_median_pace = float(np.median(quick_durations)) if quick_durations else raw_median
    fuel_penalty_per_lap = 0.055 * (circuit_median_pace / 90.0)

    rows = []
    for l in laps_raw:
        lap_num = int(l.get("lap_number") or 0)
        dur = l.get("lap_duration")
        if lap_num <= 1 or l.get("is_pit_out_lap") or dur is None:
            continue
        dur = float(dur)
        if dur <= 0 or dur > circuit_median_pace * 1.07:
            continue

        drv_num = l["driver_number"]
        drv_stints = stints_by_drv.get(drv_num, [])
        stint = next(
            (s for s in drv_stints if (s.get("lap_start") or 0) <= lap_num <= (s.get("lap_end") or total_laps)),
            None,
        )
        if stint is None:
            continue

        compound = (stint.get("compound") or "").upper()
        if compound not in {"SOFT", "MEDIUM", "HARD"}:
            continue

        stint_num = int(stint.get("stint_number") or 1)
        lap_start = int(stint.get("lap_start") or lap_num)
        tyre_age = float((stint.get("tyre_age_at_start") or 0) + (lap_num - lap_start) + 1)
        drv_code = driver_map.get(drv_num, str(drv_num))

        fuel_corr = dur - ((total_laps - lap_num) * fuel_penalty_per_lap)
        rows.append({
            "Year": year,
            "Circuit": country,
            "GroupStintID": f"{year}_{country}_{drv_code}_S{stint_num}",
            "Driver": drv_code,
            "LapNumber": float(lap_num),
            "Stint": float(stint_num),
            "Compound": compound,
            "TyreLife": tyre_age,
            "CircuitMedianPace": circuit_median_pace,
            "FuelCorrectedLapTime": fuel_corr,
        })

    if not rows:
        return pd.DataFrame()

    df = pd.DataFrame(rows).sort_values(["GroupStintID", "LapNumber"]).reset_index(drop=True)
    df["StintStartLap"] = df.groupby("GroupStintID")["LapNumber"].transform("min")
    df["StintLapIndex"] = df["LapNumber"] - df["StintStartLap"] + 1
    df["StartingTyreAge"] = df.groupby("GroupStintID")["TyreLife"].transform("min") - 1

    def clean_baseline(s):
        return s.head(7).nsmallest(2).mean()

    df["CurrentDegradation"] = df["FuelCorrectedLapTime"] - df.groupby("GroupStintID")["FuelCorrectedLapTime"].transform(clean_baseline)
    df = df[df["CurrentDegradation"] >= -0.25].reset_index(drop=True)
    if df.empty:
        return df

    df = add_bayesian_features(df)

    df["PrevLap_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(1)
    df["Prev2Lap_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(2)
    df["Prev3Lap_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(3)

    # Backfill earliest 1-3 stint laps cleanly so every lap in a stint has a valid prediction
    for col in ["PrevLap_Deg", "Prev2Lap_Deg", "Prev3Lap_Deg"]:
        df[col] = df.groupby("GroupStintID")[col].bfill().fillna(df["CurrentDegradation"])

    df["Current_Rolling3Lap_Deg"] = (
        df["CurrentDegradation"] + df["PrevLap_Deg"] + df["Prev2Lap_Deg"]
    ) / 3.0
    df["SmoothDegRate"] = (df["PrevLap_Deg"] - df["Prev3Lap_Deg"]) / 2.0
    return df


def export_openf1_strategy(session_key: int, output_path: str = "data/strategy_predictions.csv") -> int:
    """Predict pit-window probabilities for an OpenF1 session and write strategy_predictions.csv."""
    df = build_openf1_stints(session_key)
    export_cols = [
        "Year", "Circuit", "GroupStintID", "Driver", "LapNumber", "Stint",
        "Compound", "TyreLife", "CurrentDegradation",
        "Bayes_Future_Expected", "Bayes_Deg_Slope", "PitProb", "PitWindowOptimal",
    ]
    if df.empty:
        pd.DataFrame(columns=export_cols).to_csv(output_path, index=False)
        return 0

    model = load_or_train_model()
    x_pred = df[NUM_COLS + CAT_COLS].copy()
    x_pred["Circuit"] = x_pred["Circuit"].replace(CIRCUIT_TO_MODEL)

    probs = model.predict_proba(x_pred)[:, 1]
    df["PitProb"] = probs
    df["PitWindowOptimal"] = (probs >= 0.5).astype(int)

    out_df = df[export_cols].sort_values(["Circuit", "Driver", "LapNumber"])
    out_df.to_csv(output_path, index=False)
    return len(out_df)


def main():
    parser = argparse.ArgumentParser(description="Export ML strategy predictions from an OpenF1 session.")
    parser.add_argument("--session-key", type=int, required=True)
    parser.add_argument("--output", default="data/strategy_predictions.csv")
    args = parser.parse_args()

    count = export_openf1_strategy(args.session_key, args.output)
    print(f"Saved {count} ML strategy predictions to {args.output}")


if __name__ == "__main__":
    main()
