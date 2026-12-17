import csv
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


SKIP_MEASURE = "Nap du lieu vao bo nho"
LINEAR_METHOD = "quet tuyen tinh"

CUSTOM_COLOR = "#2a78d6"
LINEAR_COLOR = "#eb6834"

TITLE_MAP = {
    "MC1 tra san pham": "MC1: Tra sản phẩm",
    "MC1 tra don hang": "MC1: Tra đơn hàng",
    "MC2 xem don ke tiep": "MC2: Xem đơn kế tiếp",
    "MC2 lay don ke tiep ra": "MC2: Lấy 1.000 đơn kế tiếp ra",
    "R2 huy don theo ma va them lai": "R2: Hủy đơn theo mã và thêm lại",
}


def format_duration_ns(value_ns):
    """Đổi nano-giây sang ns, µs hoặc ms cho dễ đọc."""
    if value_ns >= 1_000_000.0:
        return "{:.1f} ms".format(value_ns / 1_000_000.0)
    if value_ns >= 1_000.0:
        return "{:.1f} µs".format(value_ns / 1_000.0)
    if value_ns >= 100.0:
        return "{:.0f} ns".format(value_ns)
    return "{:.1f} ns".format(value_ns)


def format_n_label(n_value):
    return "n = {:,}".format(n_value).replace(",", ".")


def load_benchmark_data(csv_path):
    if not os.path.isfile(csv_path):
        raise FileNotFoundError("Không tìm thấy file dữ liệu: {}".format(csv_path))

    required_cols = {"phep_do", "cach_lam", "n", "ns_trung_vi"}
    grouped = {}
    measure_order = []

    with open(csv_path, "r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames is None or not required_cols.issubset(set(reader.fieldnames)):
            raise ValueError("Thiếu cột bắt buộc trong CSV: {}".format(sorted(required_cols)))

        for row_idx, row in enumerate(reader, start=2):
            measure = (row.get("phep_do") or "").strip()
            method = (row.get("cach_lam") or "").strip()
            n_raw = (row.get("n") or "").strip()
            ns_raw = (row.get("ns_trung_vi") or "").strip()

            if not measure or not method or not n_raw or not ns_raw:
                raise ValueError("Thiếu dữ liệu ở dòng {}".format(row_idx))

            if measure == SKIP_MEASURE:
                continue

            try:
                n_val = int(n_raw)
                ns_val = float(ns_raw)
            except ValueError as exc:
                raise ValueError("Giá trị số không hợp lệ ở dòng {}: {}".format(row_idx, exc))

            if ns_val <= 0:
                raise ValueError("Giá trị ns_trung_vi phải dương ở dòng {}".format(row_idx))

            if measure not in grouped:
                grouped[measure] = {}
                measure_order.append(measure)

            bucket = "linear" if method == LINEAR_METHOD else "custom"
            grouped[measure].setdefault(n_val, {})[bucket] = ns_val

    if not measure_order:
        raise ValueError("Không có dữ liệu đo nào hợp lệ trong CSV.")

    # Kiểm tra đủ cả hai cách làm cho mỗi cặp (phep_do, n)
    for measure in measure_order:
        if not grouped[measure]:
            raise ValueError("Thiếu dữ liệu n cho phép đo '{}'".format(measure))
        for n_val, pair in grouped[measure].items():
            if "custom" not in pair or "linear" not in pair:
                raise ValueError(
                    "Thiếu cặp đối chiếu cho '{}' tại n={}".format(measure, n_val)
                )

    return measure_order, grouped


def plot_benchmarks(csv_path, out_path):
    measure_order, grouped = load_benchmark_data(csv_path)

    fig, axes = plt.subplots(2, 3, figsize=(14, 8.5))
    flat_axes = axes.flatten()

    bar_width = 0.34
    legend_handles = None
    legend_labels = None

    for idx, measure in enumerate(measure_order[: len(flat_axes)]):
        ax = flat_axes[idx]
        n_values = sorted(grouped[measure].keys())
        positions = list(range(len(n_values)))

        custom_vals = [grouped[measure][n]["custom"] for n in n_values]
        linear_vals = [grouped[measure][n]["linear"] for n in n_values]

        custom_pos = [p - bar_width / 2.0 for p in positions]
        linear_pos = [p + bar_width / 2.0 for p in positions]

        bars_custom = ax.bar(
            custom_pos,
            custom_vals,
            width=bar_width,
            color=CUSTOM_COLOR,
            label="Cấu trúc tự cài",
            zorder=3,
        )
        bars_linear = ax.bar(
            linear_pos,
            linear_vals,
            width=bar_width,
            color=LINEAR_COLOR,
            label="Quét tuyến tính",
            zorder=3,
        )

        if legend_handles is None:
            legend_handles = [bars_custom, bars_linear]
            legend_labels = ["Cấu trúc tự cài", "Quét tuyến tính"]

        ax.set_yscale("log")
        ax.set_axisbelow(True)
        ax.grid(True, axis="y", which="major", linestyle="-", linewidth=0.6, color="#d8d8d8")

        all_vals = custom_vals + linear_vals
        min_val = min(all_vals)
        max_val = max(all_vals)
        # Chừa khoảng trống phía trên trên thang log để nhãn không chạm viền ô
        ax.set_ylim(min_val * 0.45, max_val * 4.5)

        for bar in list(bars_custom) + list(bars_linear):
            height = bar.get_height()
            ax.annotate(
                format_duration_ns(height),
                xy=(bar.get_x() + bar.get_width() / 2.0, height),
                xytext=(0, 3),
                textcoords="offset points",
                ha="center",
                va="bottom",
                fontsize=8.5,
            )

        ax.set_xticks(positions)
        ax.set_xticklabels([format_n_label(n) for n in n_values], fontsize=9.5)
        ax.set_ylabel("Thời gian / thao tác (ns, thang log)", fontsize=9)
        ax.set_title(TITLE_MAP.get(measure, measure), fontsize=10.5, pad=8)

    for idx in range(len(measure_order), len(flat_axes)):
        flat_axes[idx].axis("off")

    if legend_handles is not None:
        fig.legend(
            legend_handles,
            legend_labels,
            loc="upper center",
            ncol=2,
            frameon=False,
            fontsize=10.5,
            bbox_to_anchor=(0.5, 0.97),
        )

    fig.tight_layout(rect=(0.0, 0.0, 1.0, 0.92))
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    fig.savefig(out_path, dpi=150)
    plt.close(fig)


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    csv_path = os.path.join(script_dir, "results", "ket_qua.csv")
    out_path = os.path.join(script_dir, "results", "bieu_do.png")

    try:
        plot_benchmarks(csv_path, out_path)
    except Exception as exc:
        sys.stderr.write("Lỗi khi vẽ biểu đồ: {}\n".format(exc))
        sys.exit(1)


if __name__ == "__main__":
    main()
