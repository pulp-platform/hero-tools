import numpy as np
import os
import pandas as pd
import plotly.graph_objs as go
import plotly.io as pio
import sys
from io import StringIO
from plotly.subplots import make_subplots

pio.templates.default = "simple_white"

HARDWARE_TYPES = ("cpu", "xnn", "hero")
X_OFFSETS = {"cpu": -0.25, "xnn": 0.0, "hero": 0.25}
COLORS = {
    "cpu": "#90A9BF",
    "xnn": "#7a9dcf",
    "hero": "#d48681",
}
NAMES = {
    "cpu": "CPU only",
    "xnn": "XNNPACK",
    "hero": "Accelerated",
}

########################################################
# Parsing
########################################################

def parse_hardware_type(filename):
    for hardware_type in HARDWARE_TYPES:
        if f"_{hardware_type}" in filename:
            return hardware_type
    return ""

def parse_final_summary(file_path):
    csv_str = ""
    with open(file_path, "r") as f:
        data = f.read()
        # Check if the file contains twice "Summary by node type"
        if data.count("Summary by node type") == 2:
            # Parse the line after the second occurence
            for line in data[data.index("Summary by node type", data.index("Summary by node type") + 1) :].split("\n")[1:]:
                # Break if we find an empty line (end of summary)
                if line.strip() == "":
                    break
                csv_str += line.replace(" ", "") + "\n"
    return csv_str

def parse_total_runtime(file_path):
    count, min_time, max_time, avg_time, std_time = 0, 0, 0, 0, 0
    with open(file_path, "r") as f:
        print(file_path)
        # Check if the file contains twice "Timings (microseconds):"
        if data.count("Timings (microseconds):") == 2:
            # Parse the lin right after the second occurence
            rest = data[data.index("Timings (microseconds):", data.index("Timings (microseconds):") + 1) :]
            line = rest.split("\n")[0]
            # Extract format "count=10 first=83625882 curr=83309929 min=83309929 max=84159842 avg=8.36023e+07 std=217473"
            count = int(line.split("count=")[1].split(" ")[0])
            min_time = int(line.split("min=")[1].split(" ")[0])
            max_time = int(line.split("max=")[1].split(" ")[0])
            avg_time = float(line.split("avg=")[1].split(" ")[0])
            std_time = float(line.split("std=")[1].split(" ")[0])
    # Convert to ms
    return count, min_time/1000, max_time/1000, avg_time/1000, std_time/1000

def parse_gemm_time(file_path):
    gemm_time = 0
    gemm_sizes = []
    gemm_times = []
    with open(file_path, "r") as f:
        data = f.read()
        # Find the expected gemm (first occurence of "info function cycle diff")
        if data.count("info function cycle diff") > 0:
            lines = data[data.index("info function cycle diff") :].split("\n")
            for line in lines:
                # Break at "perf cycles device: tot dma issue compute"
                if "perf cycles device: tot dma issue compute" in line:
                    break
                # Parse "enter_omp-gemm-[m]-[n]-[k] blablabla"
                if "enter_omp-gemm-" in line:
                    mnk_str = line.split("enter_omp-gemm-")[1].split(" ")[0]
                    mnk_str = mnk_str.split("-")
                    gemm_sizes.append((int(mnk_str[0]), int(mnk_str[1]), int(mnk_str[2])))
        else:
            return None
        current_gemm_idx = 0
        # Find the second occurence of "info function cycle diff"
        if data.count("info function cycle diff") > 1:
            lines = data[data.index("info function cycle diff", data.index("info function cycle diff") + 1) :].split("\n")
            t_start, t_end = 0, 0
            for line in lines:
                # Break at "perf cycles device: tot dma issue compute"
                if "perf cycles device: tot dma issue compute" in line:
                    break
                # Parse "data_in_copy_map" timestamp
                if "data_in_map" in line:
                    t_start = int(line.split(" ")[-2])
                    assert t_end == 0, "exit_omp found before data_in_copy_map"
                # Parse "exit_omp" timestamp
                if "exit_omp" in line:
                    t_end = int(line.split(" ")[-2])
                    assert t_start != 0, "data_in_copy_map not found before exit_omp"
                    # Host cycle to seconds
                    gemm_times.append((t_end - t_start) / 50e6)
                    t_start = 0
                    t_end = 0
            # Assert that the final gemm_idx is divisible by the number of gemm sizes
            if len(gemm_times) % len(gemm_sizes) != 0:
                print(f"Warning: Number of gemm times {len(gemm_times)} is not divisible by the number of gemm sizes {len(gemm_sizes)}", file=sys.stderr)
                return None
        else:
            return None
    df_dict = {"idx":[], "m":[], "n":[], "k":[], "time":[]}
    for idx in range(len(gemm_times)):
        df_dict["idx"].append(idx % len(gemm_sizes))
        df_dict["m"].append(gemm_sizes[idx % len(gemm_sizes)][0])
        df_dict["n"].append(gemm_sizes[idx % len(gemm_sizes)][1])
        df_dict["k"].append(gemm_sizes[idx % len(gemm_sizes)][2])
        df_dict["time"].append(gemm_times[idx])
    df = pd.DataFrame(df_dict)
    return df

all_summary_df = pd.DataFrame()
all_total_runtime_df = pd.DataFrame()
all_gemm_time_df = pd.DataFrame()

# Read all log files recursively in logs directory
for root, dirs, files in os.walk("logs"):
    for file in files:
        if file.endswith(".log"):
            with open(os.path.join(root, file), "r") as f:
                data = f.read()

                # Get operator details
                summary = parse_final_summary(os.path.join(root, file))
                if summary == "":
                    continue
                summary_df = pd.read_csv(StringIO(summary), delimiter=",")
                # Remove cols that we don't need (mem KB, times called)
                summary_df = summary_df.drop(columns=["memKB", "timescalled"])
                # Remove trailing '%' in (avg%, cdf%) columns
                summary_df = summary_df.apply(lambda x: x.apply(lambda y: float(y.rstrip("%")) if (isinstance(y, str) and "%" in y) else y))
                # Keep only 4 significant digits
                summary_df = summary_df.apply(lambda x: x.apply(lambda y: float(f"{y:.4g}") if isinstance(y, float) else y))
                # Add hardware type
                hardware_type = parse_hardware_type(file)
                if hardware_type == "":
                    print(f"Warning: No hardware type found in {file}", file=sys.stderr)
                    continue
                summary_df.insert(0, "hardware_type", hardware_type)
                # Add network type
                summary_df.insert(0, "network_type", file.split("_" + hardware_type)[0])
                # Add run identifier
                run_identifier = root.split("/")[-1]
                summary_df.insert(0, "run_identifier", run_identifier)

                all_summary_df = pd.concat([all_summary_df, summary_df])

                # Get total runtime
                total_runtime_row = parse_total_runtime(os.path.join(root, file))
                if total_runtime_row == (0, 0, 0, 0, 0):
                    continue
                # Keep only 4 significant digits
                total_runtime_row = (total_runtime_row[0], float(f"{total_runtime_row[1]:.4g}"), float(f"{total_runtime_row[2]:.4g}"), float(f"{total_runtime_row[3]:.4g}"), float(f"{total_runtime_row[4]:.4g}"))
                total_runtime_df = pd.DataFrame([total_runtime_row], columns=["count", "min", "max", "avg", "std"])
                # Add hardware type
                total_runtime_df.insert(0, "hardware_type", hardware_type)
                # Add network type
                network_type = file.split("_" + hardware_type)[0]
                total_runtime_df.insert(0, "network_type", network_type)
                # Add run identifier
                total_runtime_df.insert(0, "run_identifier", run_identifier)
                # Issue a warning if (network_type, hardare_type) is not unique
                if (not all_total_runtime_df.empty) and (network_type in all_total_runtime_df["hardware_type"]) and (hardware_type in all_total_runtime_df["hardware_type"]):
                    print(f"Warning: (network_type, hardware_type) is not unique in {file}", file=sys.stderr)
                all_total_runtime_df = pd.concat([all_total_runtime_df, total_runtime_df])

                # Get gemm time
                gemm_time = parse_gemm_time(os.path.join(root, file))
                if gemm_time is None:
                    continue
                # Convert in ms and keep only 4 significant digits
                gemm_time["time"] = gemm_time["time"].apply(lambda x: float(f"{x*1000:.4g}"))
                # Add hardware type, network type, and run identifier
                gemm_time.insert(0, "hardware_type", hardware_type)
                gemm_time.insert(0, "network_type", network_type)
                gemm_time.insert(0, "run_identifier", run_identifier)
                all_gemm_time_df = pd.concat([all_gemm_time_df, gemm_time])


#print(all_summary_df)
#print(all_total_runtime_df)

########################################################
# Processing
########################################################

avg_gemm_time_df = all_gemm_time_df.groupby(["network_type", "hardware_type", "idx", "m", "n", "k"])["time"].mean().reset_index()
# Add the optimal runtime (m * n * k * (1/30e5) * 1000) in ms
avg_gemm_time_df["optimal_runtime"] = avg_gemm_time_df.apply(lambda row: row["m"] * row["n"] * row["k"] / 16 / 30e6 * 1000, axis=1)
avg_gemm_time_df["utilization"] = avg_gemm_time_df["optimal_runtime"] / avg_gemm_time_df["time"] * 100

print(avg_gemm_time_df.to_string())

########################################################
# Plotting
########################################################

plot_df = (
    all_total_runtime_df.drop_duplicates(subset=["network_type", "hardware_type"], keep="last")[
        ["network_type", "hardware_type", "min", "max", "avg"]
    ]
    .rename(
        columns={
            "network_type": "model",
            "hardware_type": "type",
            "min": "runtime_min",
            "max": "runtime_max",
            "avg": "runtime",
        }
    )
)

models_with_both = plot_df.groupby("model")["type"].nunique()
models_with_both = models_with_both[models_with_both >= 2].index.tolist()

ordered_model = [
    m
    for m in [
        "resnet10",
        "resnet18",
        "squeezenet",
        "mobilenet_v1",
        "mobilenet_v2",
        "mobilenet_v3",
        "efficientnet_b0",
        "tiny_vit_5m",
        "tiny_vit_11m",
        "maxvit",
    ]
    if m in models_with_both
]

df_copy = plot_df[plot_df["model"].isin(ordered_model)].copy()

df_copy["x"] = df_copy.apply(
    lambda row: ordered_model.index(row["model"]) + X_OFFSETS[row["type"]],
    axis=1,
)

fig = make_subplots(rows=1, cols=1)

for model_idx, model in enumerate(ordered_model):
    subdf = df_copy[df_copy["model"] == model].copy()
    host_time = subdf[subdf["type"] == "cpu"]["runtime"].values[0]
    subdf["speedup"] = host_time / subdf["runtime"]
    subdf["speedup_min"] = host_time / subdf["runtime_max"]
    subdf["speedup_max"] = host_time / subdf["runtime_min"]
    for hw_type in HARDWARE_TYPES:
        if hw_type not in subdf["type"].values:
            continue
        type_df = subdf[subdf["type"] == hw_type]
        fig.add_trace(
            go.Bar(
                x=type_df["x"],
                y=type_df["speedup"],
                marker_color=COLORS[hw_type],
                showlegend=model_idx == 0,
                name=NAMES[hw_type],
                error_y=dict(
                    type="data",
                    symmetric=False,
                    array=type_df["speedup_max"] - type_df["speedup"],
                    arrayminus=type_df["speedup"] - type_df["speedup_min"],
                    color="rgba(30, 30, 30, 0.8)",
                    thickness=1.5,
                    width=6,
                ),
            ),
        )
        if hw_type != "cpu":
            fig.add_annotation(
                x=type_df["x"].values[0],
                y=type_df["speedup_max"].values[0] + 1,
                text="{:.1f}".format(type_df["speedup"].values[0]),
                showarrow=False,
                font=dict(size=20),
            )

fig.add_scatter(
    x=[-0.5, len(ordered_model) - 0.5],
    y=[1, 1],
    showlegend=False,
    mode="lines",
    line=dict(
        dash="dash",
        width=1,
        color="rgba(50, 50, 150, 0.65)",
    ),
)

fig.update_xaxes(
    tickvals=[x for x in range(len(ordered_model))],
    ticktext=ordered_model,
    tickangle=35,
)

fig.update_layout(
    font_family="Times New Roman",
    font_size=22,
)

fig.update_yaxes(title_text="Speedup (Resp. to Host)")
fig.update_layout(
    legend=dict(
        yanchor="bottom",
        y=1.05,
        xanchor="center",
        x=0.5,
        orientation="h",
    )
)
fig.update_layout(width=800, height=700)

output_path = os.path.join(os.path.dirname(__file__), "total_runtime_speedup.svg")
pio.write_image(fig, output_path, format="svg", engine="kaleido", width=800, height=590)
print(f"Wrote plot to {output_path}", file=sys.stderr)

#
# Processing
#

all_total_runtime_df["range%"] = (all_total_runtime_df["max"] - all_total_runtime_df["min"]) / all_total_runtime_df["avg"] * 100
