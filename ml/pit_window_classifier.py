import os
import warnings
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from sklearn.base import clone
from sklearn.model_selection import GroupKFold
from sklearn.preprocessing import StandardScaler, OneHotEncoder
from sklearn.compose import ColumnTransformer
from sklearn.pipeline import make_pipeline
from sklearn.linear_model import LogisticRegression
from sklearn.neural_network import MLPClassifier
from xgboost import XGBClassifier
from sklearn.metrics import (
    accuracy_score, precision_score, recall_score, f1_score,
    roc_auc_score, log_loss, confusion_matrix, roc_curve
)

warnings.filterwarnings("ignore")

# 1. Load master dataset & sort chronologically within each stint
df = pd.read_csv("data/f1_master_stints.csv")
df = df.sort_values(["GroupStintID", "LapNumber"]).reset_index(drop=True)

# 2. Compute recursive Bayesian State-Space Filter features (strictly causal up to Lap t)
def add_bayesian_features(df_in):
    kalman_pred, kalman_slope = [], []
    R, Q_level, Q_slope = 0.08, 0.005, 0.0005

    for _, grp in df_in.groupby("GroupStintID", sort=False):
        # At the end of Lap t, we know CurrentDegradation (Lap t) to predict Laps t+1 and t+2
        cur_degs = grp["CurrentDegradation"].values
        level, slope = cur_degs[0], 0.06
        P00, P01, P11 = 0.1, 0.0, 0.01

        for z in cur_degs:
            innovation = z - level
            S = P00 + R
            K0, K1 = P00 / S, P01 / S
            level += K0 * innovation
            slope += K1 * innovation
            P00_n, P01_n, P11_n = (1 - K0) * P00, (1 - K0) * P01, P11 - K1 * P01

            # Expected degradation 1.5 laps into the future (average of t+1 and t+2)
            kalman_pred.append(level + 1.5 * slope)
            kalman_slope.append(slope)

            level += slope
            P00 = P00_n + 2 * P01_n + P11_n + Q_level
            P01 = P01_n + P11_n
            P11 = P11_n + Q_slope

    df_in["Bayes_Future_Expected"] = kalman_pred
    df_in["Bayes_Deg_Slope"] = kalman_slope
    return df_in

df = add_bayesian_features(df)
df_clf = df.dropna(subset=["Future2Lap_Mean_Deg", "Rolling3Lap_Mean_Deg"]).copy()

# Engineer current 3-lap rolling mean (including Lap t, which just finished as the car crosses the line)
df_clf["Current_Rolling3Lap_Deg"] = (
    df_clf["CurrentDegradation"] + df_clf["PrevLap_Deg"] + df_clf["Prev2Lap_Deg"]
) / 3.0

# 3. Strict Chronological Split: Train on 2022-2024 -> Test on Unseen 2025 Season
train_df = df_clf[df_clf["Year"].isin([2022, 2023, 2024])].copy()
test_df  = df_clf[df_clf["Year"] == 2025].copy()

maj_baseline = max(test_df["PitWindowOptimal"].mean(), 1 - test_df["PitWindowOptimal"].mean()) * 100
print("=== STAGE 2 PIT-WINDOW CLASSIFIER DATASET ===")
print(f"Train (2022-2024): {len(train_df)} laps | Test (Unseen 2025): {len(test_df)} laps")
print(
    f"Positive Class Rate (PitWindowOptimal = 1): "
    f"Train={train_df['PitWindowOptimal'].mean()*100:.1f}%, "
    f"Test={test_df['PitWindowOptimal'].mean()*100:.1f}% "
    f"(2025 Majority Baseline Acc: {maj_baseline:.1f}%)\n"
)

num_cols = [
    "TyreLife", "StintLapIndex", "StartingTyreAge", "CircuitMedianPace",
    "CurrentDegradation", "PrevLap_Deg", "Current_Rolling3Lap_Deg", "SmoothDegRate",
    "Bayes_Future_Expected", "Bayes_Deg_Slope"
]
cat_cols = ["Compound", "Circuit"]

X_train, y_train = train_df[num_cols + cat_cols], train_df["PitWindowOptimal"].values
X_test,  y_test  = test_df[num_cols + cat_cols],  test_df["PitWindowOptimal"].values
groups_train     = train_df["GroupStintID"].values

pre = ColumnTransformer([
    ("num", StandardScaler(), num_cols),
    ("cat", OneHotEncoder(drop="first", sparse_output=False, handle_unknown="ignore"), cat_cols)
])

# 4. 5-Fold GroupKFold Alpha Tuning on 2022-2024 Dev Set ONLY (Optimized by LogLoss)
alphas = [0.1, 0.5, 1.0, 2.0, 5.0]
gkf = GroupKFold(n_splits=5)

best_alpha = None
best_val_loss = float("inf")

print("=== 5-FOLD GROUPKFOLD ALPHA TUNING (2022-2024 DEV SET ONLY) ===")
for a in alphas:
    tr_losses, va_losses, va_aucs = [], [], []
    for tr_idx, va_idx in gkf.split(X_train, y_train, groups_train):
        pipe = make_pipeline(
            clone(pre),
            MLPClassifier(hidden_layer_sizes=(64, 32), activation="relu", alpha=a, max_iter=400, random_state=42)
        )
        pipe.fit(X_train.iloc[tr_idx], y_train[tr_idx])
        tr_probs = pipe.predict_proba(X_train.iloc[tr_idx])[:, 1]
        va_probs = pipe.predict_proba(X_train.iloc[va_idx])[:, 1]

        tr_losses.append(log_loss(y_train[tr_idx], tr_probs))
        va_losses.append(log_loss(y_train[va_idx], va_probs))
        va_aucs.append(roc_auc_score(y_train[va_idx], va_probs))

    mean_tr = np.mean(tr_losses)
    mean_va = np.mean(va_losses)
    mean_auc = np.mean(va_aucs)
    print(
        f"alpha={a:<4} | CV Train LogLoss: {mean_tr:.4f} | CV Val LogLoss: {mean_va:.4f} "
        f"| Gap: {mean_va - mean_tr:+.4f} | CV Val ROC-AUC: {mean_auc:.4f}"
    )

    if mean_va < best_val_loss:
        best_val_loss = mean_va
        best_alpha = a

print(f"-> Selected best alpha from CV: {best_alpha} (CV Val LogLoss: {best_val_loss:.4f})\n")

# 5. Refit Selected Models on Full 2022-2024 -> Final Test on Unseen 2025 Season
models = {
    "LogisticRegression (Baseline)":       LogisticRegression(C=1.0, max_iter=1000, random_state=42),
    f"MLPClassifier (64,32) α={best_alpha}": MLPClassifier(hidden_layer_sizes=(64, 32), activation="relu", alpha=best_alpha, max_iter=400, random_state=42),
    "XGBClassifier (depth=3)":             XGBClassifier(n_estimators=150, max_depth=3, learning_rate=0.05, eval_metric="logloss", random_state=42)
}

print("=== 2025 UNSEEN SEASON CLASSIFICATION PERFORMANCE (Default Threshold τ = 0.50) ===")
best_probs = None
for name, mod in models.items():
    pipe = make_pipeline(clone(pre), mod)
    pipe.fit(X_train, y_train)
    probs = pipe.predict_proba(X_test)[:, 1]
    preds = (probs >= 0.50).astype(int)

    acc  = accuracy_score(y_test, preds) * 100
    prec = precision_score(y_test, preds)
    rec  = recall_score(y_test, preds)
    f1   = f1_score(y_test, preds)
    auc  = roc_auc_score(y_test, probs)
    loss = log_loss(y_test, probs)
    print(f"{name:30s} | Acc: {acc:5.1f}% | Prec: {prec:.3f} | Rec: {rec:.3f} | F1: {f1:.3f} | ROC-AUC: {auc:.3f} | LogLoss: {loss:.3f}")
    if "MLPClassifier" in name:
        best_probs = probs

# 6. Hold Model Constant, Change Only Decision Threshold τ
print("\n=== PIT-WALL DECISION POLICY EXPERIMENT (MLPClassifier Held Fixed, Varying τ) ===")
for tau in [0.30, 0.50, 0.70]:
    y_hat = (best_probs >= tau).astype(int)
    tn, fp, fn, tp = confusion_matrix(y_test, y_hat).ravel()
    prec = precision_score(y_test, y_hat)
    rec  = recall_score(y_test, y_hat)
    f1   = f1_score(y_test, y_hat)
    print(f"Threshold τ={tau:.2f} | TP={tp:4d}, FP={fp:4d}, FN={fn:4d}, TN={tn:4d} | Precision: {prec:.3f} | Recall: {rec:.3f} | F1: {f1:.3f}")

# 7. Plot ROC Curve with Pit-Wall Operating Points
fpr, tpr, _ = roc_curve(y_test, best_probs)
auc_val = roc_auc_score(y_test, best_probs)

plt.figure(figsize=(8, 6))
plt.plot(fpr, tpr, color="#8C1D40", linewidth=2.5, label=f"Hybrid Bayes + MLP Classifier (2025 ROC-AUC = {auc_val:.3f})")
plt.plot([0, 1], [0, 1], linestyle="--", color="gray", label="Random Guess Baseline")

for tau, color, desc in [
    (0.30, "green", "τ=0.30 (Aggressive Undercut / High Recall)"),
    (0.50, "blue",  "τ=0.50 (Balanced Default Policy)"),
    (0.70, "red",   "τ=0.70 (Conservative / High Precision)")
]:
    y_hat = (best_probs >= tau).astype(int)
    tn, fp, fn, tp = confusion_matrix(y_test, y_hat).ravel()
    plt.scatter([fp / (fp + tn)], [tp / (tp + fn)], color=color, s=90, zorder=5,
                label=f"{desc}: Recall={tp/(tp+fn):.2f}, FPR={fp/(fp+tn):.2f}")

plt.xlabel("False Positive Rate (Pit Too Early Rate)")
plt.ylabel("True Positive Rate / Recall (Tire Cliff Catch Rate)")
plt.title("2025 Unseen Season: F1 Pit-Window Classifier ROC Curve & Threshold Policies")
plt.legend(loc="lower right")
plt.grid(True, alpha=0.3)
os.makedirs("docs", exist_ok=True)
plt.savefig("docs/pit_classifier_roc.png", dpi=150, bbox_inches="tight")
print("\nSaved ROC curve to docs/pit_classifier_roc.png!")