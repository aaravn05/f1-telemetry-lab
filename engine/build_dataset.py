import os
import warnings
import fastf1
import numpy as np
import pandas as pd
from sklearn.preprocessing import StandardScaler, OneHotEncoder
from sklearn.compose import ColumnTransformer
from sklearn.pipeline import make_pipeline
from sklearn.linear_model import Ridge
from sklearn.neural_network import MLPRegressor
from xgboost import XGBRegressor
from sklearn.metrics import mean_absolute_error, r2_score

warnings.filterwarnings("ignore")
os.makedirs("data/cache", exist_ok=True)
fastf1.Cache.enable_cache("data/cache")

# 1. Define 8 diverse F1 circuits across 3 seasons (24 Grand Prix sessions!)
circuits = ["Bahrain", "Saudi Arabia", "Spain", "Great Britain", "Hungary", "Italy", "Japan", "United States"]
years = [2022, 2023, 2024, 2025]

all_laps = []
for year in years:
    for gp in circuits:
        try:
            print(f"Fetching {year} {gp} Grand Prix...")
            session = fastf1.get_session(year, gp, "R")
            session.load(telemetry=False, weather=False)
            
            laps = session.laps.pick_quicklaps().pick_wo_box().copy()
            # Filter out wet/intermediate tire laps and non-green flag laps
            laps = laps[
                (laps["LapNumber"] > 1) &
                (laps["TrackStatus"] == "1") &
                (laps["Compound"].isin(["SOFT", "MEDIUM", "HARD"]))
            ].copy()
            
            if len(laps) < 100:
                print(f"  -> Skipping {year} {gp} (Wet/Interrupted race: only {len(laps)} clean dry laps)")
                continue
                
            laps["LapTimeSeconds"] = laps["LapTime"].dt.total_seconds()
            
            # Scale fuel weight penalty proportionally to circuit lap length (~0.055s per 90s lap)
            circuit_median_pace = laps["LapTimeSeconds"].median()
            fuel_penalty_per_lap = 0.055 * (circuit_median_pace / 90.0)
            
            laps["RemainingFuelLaps"] = session.total_laps - laps["LapNumber"]
            laps["FuelCorrectedLapTime"] = laps["LapTimeSeconds"] - (laps["RemainingFuelLaps"] * fuel_penalty_per_lap)
            laps["CircuitMedianPace"] = circuit_median_pace
            laps["Year"] = year
            laps["Circuit"] = gp
            laps["GroupStintID"] = f"{year}_{gp}_" + laps["Driver"] + "_S" + laps["Stint"].astype(int).astype(str)
            all_laps.append(laps)
        except Exception as e:
            print(f"  -> Could not load {year} {gp}: {e}")

df = pd.concat(all_laps, ignore_index=True).sort_values(["GroupStintID", "LapNumber"]).reset_index(drop=True)

# 2. Engineer Shift-Invariant Stint & Live Telemetry Features
df["StintStartLap"] = df.groupby("GroupStintID")["LapNumber"].transform("min")
df["StintLapIndex"] = df["LapNumber"] - df["StintStartLap"] + 1
df["StartingTyreAge"] = df.groupby("GroupStintID")["TyreLife"].transform("min") - 1

def get_clean_baseline(s):
    return s.head(7).nsmallest(2).mean()

df["CurrentDegradation"] = df["FuelCorrectedLapTime"] - df.groupby("GroupStintID")["FuelCorrectedLapTime"].transform(get_clean_baseline)

# Past lag features (known before Lap t completes)
df["PrevLap_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(1)
df["Prev2Lap_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(2)
df["Prev3Lap_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(3)
df["Rolling3Lap_Mean_Deg"] = (df["PrevLap_Deg"] + df["Prev2Lap_Deg"] + df["Prev3Lap_Deg"]) / 3.0
df["SmoothDegRate"] = (df["PrevLap_Deg"] - df["Prev3Lap_Deg"]) / 2.0

# Forward-looking pit window target for Stage 2 (known after Lap t completes)
df["NextLap1_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(-1)
df["NextLap2_Deg"] = df.groupby("GroupStintID")["CurrentDegradation"].shift(-2)
df["Future2Lap_Mean_Deg"] = (df["NextLap1_Deg"] + df["NextLap2_Deg"]) / 2.0
df["PitWindowOptimal"] = (df["Future2Lap_Mean_Deg"] >= 1.25).astype(int)

stint_len = df.groupby("GroupStintID")["LapNumber"].transform("count")
df_clean = df[(stint_len >= 7) & (df["CurrentDegradation"] >= -0.25)].dropna(
    subset=["Rolling3Lap_Mean_Deg", "CurrentDegradation"]
).copy()

# Save master dataset to data/f1_master_stints.csv
save_cols = [
    "Year", "Circuit", "GroupStintID", "Driver", "Team", "LapNumber", "Stint",
    "Compound", "TyreLife", "StintLapIndex", "StartingTyreAge", "CircuitMedianPace",
    "PrevLap_Deg", "Prev2Lap_Deg", "Prev3Lap_Deg", "Rolling3Lap_Mean_Deg", "SmoothDegRate",
    "CurrentDegradation", "Future2Lap_Mean_Deg", "PitWindowOptimal"
]
df_clean[save_cols].to_csv("data/f1_master_stints.csv", index=False)
print(f"\nSaved data/f1_master_stints.csv! Total clean laps: {len(df_clean)} | Stints: {df_clean['GroupStintID'].nunique()}")

# 3. Evaluate Global Multi-Circuit Generalization (Train: 2022-2023 -> Test: Unseen 2024 Season!)
train_df = df_clean[df_clean["Year"].isin([2022, 2023, 2024])].copy()
test_df  = df_clean[df_clean["Year"] == 2025].copy()

print(f"\n=== GLOBAL MULTI-CIRCUIT HOLDOUT (Train: 2022-2024 [{len(train_df)} laps] -> Test: 2025 [{len(test_df)} laps]) ===")
num_cols = [
    "TyreLife", "StintLapIndex", "StartingTyreAge", "CircuitMedianPace",
    "PrevLap_Deg", "Prev2Lap_Deg", "Rolling3Lap_Mean_Deg", "SmoothDegRate"
]
cat_cols = ["Compound", "Circuit"]

X_train, y_train = train_df[num_cols + cat_cols], train_df["CurrentDegradation"].values
X_test,  y_test  = test_df[num_cols + cat_cols],  test_df["CurrentDegradation"].values

pre = ColumnTransformer([
    ("num", StandardScaler(), num_cols),
    ("cat", OneHotEncoder(drop="first", sparse_output=False, handle_unknown="ignore"), cat_cols)
])

models = {
    "MLP (64,32) α=2.0": MLPRegressor(hidden_layer_sizes=(64, 32), alpha=2.0, max_iter=400, random_state=42),
    "Ridge (λ=10.0)":    Ridge(alpha=10.0),
    "XGBoost (depth=3)": XGBRegressor(n_estimators=150, max_depth=3, learning_rate=0.05, random_state=42)
}

for name, mod in models.items():
    pipe = make_pipeline(pre, mod)
    pipe.fit(X_train, y_train)
    tr_mae = mean_absolute_error(y_train, pipe.predict(X_train))
    te_preds = pipe.predict(X_test)
    te_mae = mean_absolute_error(y_test, te_preds)
    te_r2  = r2_score(y_test, te_preds)
    mean_res = np.mean(y_test - te_preds)
    print(f"{name:20s} | 22-24 Train MAE: {tr_mae:.4f}s | 2025 Global Test MAE: {te_mae:.4f}s | 2025 R²: {te_r2:.3f} | Mean Res: {mean_res:+.4f}s")
    if name == "MLP (64,32) α=2.0":
        test_df["MLP_Pred"] = te_preds

print("\n=== 2025 UNSEEN TEST PERFORMANCE BREAKDOWN BY CIRCUIT (MLP 64,32) ===")
for circuit, grp in test_df.groupby("Circuit"):
    c_mae = mean_absolute_error(grp["CurrentDegradation"], grp["MLP_Pred"])
    c_r2  = r2_score(grp["CurrentDegradation"], grp["MLP_Pred"])
    print(f"{circuit:16s} | Laps: {len(grp):4d} | 2025 Test MAE: {c_mae:.4f}s | 2025 Test R²: {c_r2:.3f}")