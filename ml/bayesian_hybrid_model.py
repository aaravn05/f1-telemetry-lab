import numpy as np
import pandas as pd
from sklearn.preprocessing import StandardScaler, OneHotEncoder
from sklearn.compose import ColumnTransformer
from sklearn.pipeline import make_pipeline
from sklearn.linear_model import Ridge
from sklearn.neural_network import MLPRegressor
from xgboost import XGBRegressor
from sklearn.metrics import mean_absolute_error, r2_score
from sklearn.model_selection import GroupKFold
from sklearn.base import clone

# 1. Load our 14,863-lap master dataset instantly!
df = pd.read_csv("data/f1_master_stints.csv")

# 2. Implement a 1D Recursive Bayesian State-Space Filter (Kalman Filter) per Stint
#    State vector x_k = [true_degradation, degradation_rate_per_lap]^T
#    Strictly causal: at row t, we only use observations up to PrevLap_Deg (t-1)!
def compute_bayesian_stint_states(df_in):
    kalman_pred_next = []
    kalman_slope = []
    
    # Measurement noise variance R (single-lap driver/traffic jitter ~0.25s^2)
    # Process noise Q (how much true degradation rate changes lap-to-lap)
    R = 0.08
    Q_level = 0.005
    Q_slope = 0.0005

    for stint_id, grp in df_in.groupby("GroupStintID", sort=False):
        prev_degs = grp["PrevLap_Deg"].values
        
        # Prior state at start of stint: [degradation = 0.0s, rate = 0.06s/lap]
        level = prev_degs[0]
        slope = 0.06
        P00, P01, P11 = 0.1, 0.0, 0.01  # State covariance matrix
        
        for z in prev_degs:
            # 1. Bayesian Update Step using observed PrevLap_Deg (z = y_{t-1})
            innovation = z - level
            S = P00 + R
            K0 = P00 / S
            K1 = P01 / S
            
            level = level + K0 * innovation
            slope = slope + K1 * innovation
            
            P00_new = (1 - K0) * P00
            P01_new = (1 - K0) * P01
            P11_new = P11 - K1 * P01
            
            # 2. Bayesian Predict Step for CURRENT Lap t (theta_{t | t-1})
            pred_current_lap = level + slope
            kalman_pred_next.append(pred_current_lap)
            kalman_slope.append(slope)
            
            # Propagate state & uncertainty forward 1 lap
            level = pred_current_lap
            P00 = P00_new + 2 * P01_new + P11_new + Q_level
            P01 = P01_new + P11_new
            P11 = P11_new + Q_slope

    df_in["Bayes_Expected_Deg"] = kalman_pred_next
    df_in["Bayes_Deg_Slope"] = kalman_slope
    return df_in

df = df.sort_values(["GroupStintID", "LapNumber"]).reset_index(drop=True)
df = compute_bayesian_stint_states(df)

# Engineer Relative Pace Loss % (Normalizes degradation by circuit lap length!)
df["PrevLap_PctLoss"] = (df["PrevLap_Deg"] / df["CircuitMedianPace"]) * 100.0

# 3. Split Development Set (2022-2024) vs. Withheld Test Set (2025)
train_df = df[df["Year"].isin([2022, 2023, 2024])].copy()
test_df  = df[df["Year"] == 2025].copy()

num_cols = [
    "TyreLife", "StintLapIndex", "StartingTyreAge", "CircuitMedianPace",
    "PrevLap_Deg", "Prev2Lap_Deg", "Rolling3Lap_Mean_Deg", "SmoothDegRate",
    "Bayes_Expected_Deg", "Bayes_Deg_Slope", "PrevLap_PctLoss"
]
cat_cols = ["Compound", "Circuit"]

X_train, y_train = train_df[num_cols + cat_cols], train_df["CurrentDegradation"].values
X_test,  y_test  = test_df[num_cols + cat_cols],  test_df["CurrentDegradation"].values
groups_train     = train_df["GroupStintID"].values

pre = ColumnTransformer([
    ("num", StandardScaler(), num_cols),
    ("cat", OneHotEncoder(drop="first", sparse_output=False, handle_unknown="ignore"), cat_cols)
])

# 4. 5-Fold GroupKFold Hyperparameter Sweep for MLP alpha (2022-2024 ONLY)
alphas = [0.1, 0.5, 1.0, 2.0, 5.0]
gkf = GroupKFold(n_splits=5)

best_alpha = None
best_val_mae = float("inf")

print("=== 5-FOLD GROUPKFOLD ALPHA TUNING (2022-2024 DEV SET ONLY) ===")
for a in alphas:
    tr_maes, va_maes = [], []
    for tr_idx, va_idx in gkf.split(X_train, y_train, groups_train):
        pipe = make_pipeline(
            clone(pre),
            MLPRegressor(hidden_layer_sizes=(64, 32), alpha=a, max_iter=400, random_state=42)
        )
        pipe.fit(X_train.iloc[tr_idx], y_train[tr_idx])
        tr_maes.append(mean_absolute_error(y_train[tr_idx], pipe.predict(X_train.iloc[tr_idx])))
        va_maes.append(mean_absolute_error(y_train[va_idx], pipe.predict(X_train.iloc[va_idx])))

    mean_tr = np.mean(tr_maes)
    mean_va = np.mean(va_maes)
    print(f"alpha={a:<4} | CV Train MAE: {mean_tr:.4f}s | CV Val MAE: {mean_va:.4f}s | Gap: {mean_va - mean_tr:+.4f}s")

    if mean_va < best_val_mae:
        best_val_mae = mean_va
        best_alpha = a

print(f"-> Selected best alpha from CV: {best_alpha} (CV Val MAE: {best_val_mae:.4f}s)\n")

# 5. Refit Selected Configuration on Full 2022-2024 -> Final Test on Unseen 2025
print("=== HYBRID BAYESIAN STATE-SPACE + ML MODELS (2025 UNSEEN SEASON) ===")
models = {
    f"MLP (64,32) α={best_alpha} + Bayes": MLPRegressor(hidden_layer_sizes=(64, 32), alpha=best_alpha, max_iter=400, random_state=42),
    "Ridge (λ=10.0) + Bayes":            Ridge(alpha=10.0),
    "XGBoost (depth=3) + Bayes":         XGBRegressor(n_estimators=150, max_depth=3, learning_rate=0.05, random_state=42)
}

for name, mod in models.items():
    pipe = make_pipeline(clone(pre), mod)
    pipe.fit(X_train, y_train)
    tr_mae = mean_absolute_error(y_train, pipe.predict(X_train))
    te_preds = pipe.predict(X_test)
    te_mae = mean_absolute_error(y_test, te_preds)
    te_r2  = r2_score(y_test, te_preds)
    print(f"{name:27s} | 22-24 Train MAE: {tr_mae:.4f}s | 2025 Global Test MAE: {te_mae:.4f}s | 2025 R²: {te_r2:.3f}")
    if "XGBoost" in name:
        test_df["Best_Pred"] = te_preds

print("\n=== UPDATED 2025 CIRCUIT BREAKDOWN (WITH BAYESIAN STATE FILTER) ===")
for circuit, grp in test_df.groupby("Circuit"):
    c_mae = mean_absolute_error(grp["CurrentDegradation"], grp["Best_Pred"])
    c_r2  = r2_score(grp["CurrentDegradation"], grp["Best_Pred"])
    print(f"{circuit:16s} | Laps: {len(grp):4d} | 2025 Test MAE: {c_mae:.4f}s | 2025 Test R²: {c_r2:.3f} | TireDeg Std: {grp['CurrentDegradation'].std():.3f}s")