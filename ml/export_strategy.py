"""Export 2025 pit-window probabilities and Bayesian features for the C++ strategy engine."""

import argparse
import warnings
import numpy as np
import pandas as pd
from sklearn.base import clone
from sklearn.compose import ColumnTransformer
from sklearn.metrics import roc_auc_score
from sklearn.model_selection import GroupKFold
from sklearn.neural_network import MLPClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import OneHotEncoder, StandardScaler

warnings.filterwarnings("ignore")


def add_bayesian_features(df_in: pd.DataFrame) -> pd.DataFrame:
    """Compute strictly causal recursive Bayesian Kalman filter degradation features per stint."""
    kalman_pred, kalman_slope = [], []
    r_var, q_level, q_slope = 0.08, 0.005, 0.0005

    for _, grp in df_in.groupby("GroupStintID", sort=False):
        cur_degs = grp["CurrentDegradation"].values
        level, slope = cur_degs[0], 0.06
        p00, p01, p11 = 0.1, 0.0, 0.01

        for z in cur_degs:
            innovation = z - level
            s = p00 + r_var
            k0, k1 = p00 / s, p01 / s
            level += k0 * innovation
            slope += k1 * innovation
            p00_n, p01_n, p11_n = (1 - k0) * p00, (1 - k0) * p01, p11 - k1 * p01

            kalman_pred.append(level + 1.5 * slope)
            kalman_slope.append(slope)

            level += slope
            p00 = p00_n + 2 * p01_n + p11_n + q_level
            p01 = p01_n + p11_n
            p11 = p11_n + q_slope

    df_in["Bayes_Future_Expected"] = kalman_pred
    df_in["Bayes_Deg_Slope"] = kalman_slope
    return df_in


def main() -> None:
    parser = argparse.ArgumentParser(description="Export ML strategy predictions to CSV.")
    parser.add_argument("--input", default="data/f1_master_stints.csv")
    parser.add_argument("--output", default="data/strategy_predictions.csv")
    args = parser.parse_args()

    df = pd.read_csv(args.input).sort_values(["GroupStintID", "LapNumber"]).reset_index(drop=True)
    df = add_bayesian_features(df)
    df_clf = df.dropna(subset=["Future2Lap_Mean_Deg", "Rolling3Lap_Mean_Deg"]).copy()
    df_clf["Current_Rolling3Lap_Deg"] = (
        df_clf["CurrentDegradation"] + df_clf["PrevLap_Deg"] + df_clf["Prev2Lap_Deg"]
    ) / 3.0

    train_df = df_clf[df_clf["Year"].isin([2022, 2023, 2024])].copy()
    test_df = df_clf[df_clf["Year"] == 2025].copy()

    num_cols = [
        "TyreLife", "StintLapIndex", "StartingTyreAge", "CircuitMedianPace",
        "CurrentDegradation", "PrevLap_Deg", "Current_Rolling3Lap_Deg", "SmoothDegRate",
        "Bayes_Future_Expected", "Bayes_Deg_Slope",
    ]
    cat_cols = ["Compound", "Circuit"]

    pre = ColumnTransformer([
        ("num", StandardScaler(), num_cols),
        ("cat", OneHotEncoder(drop="first", sparse_output=False, handle_unknown="ignore"), cat_cols),
    ])

    x_train, y_train = train_df[num_cols + cat_cols], train_df["PitWindowOptimal"].values
    x_test, y_test = test_df[num_cols + cat_cols], test_df["PitWindowOptimal"].values
    groups_train = train_df["GroupStintID"].values

    # Tune regularization alpha on 2022-2024 only (matching pit_window_classifier.py)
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
    test_df["PitProb"] = final_pipe.predict_proba(x_test)[:, 1]
    holdout_auc = roc_auc_score(y_test, test_df["PitProb"])

    export_cols = [
        "Year", "Circuit", "GroupStintID", "Driver", "LapNumber", "Stint",
        "Compound", "TyreLife", "CurrentDegradation",
        "Bayes_Future_Expected", "Bayes_Deg_Slope", "PitProb", "PitWindowOptimal",
    ]
    out_df = test_df[export_cols].sort_values(["Circuit", "Driver", "LapNumber"])
    out_df.to_csv(args.output, index=False)

    print(f"Best CV alpha={best_alpha} (CV ROC-AUC={best_auc:.3f}) | 2025 Holdout ROC-AUC={holdout_auc:.3f}")
    print(f"Exported {len(out_df)} rows to {args.output}")


if __name__ == "__main__":
    main()
