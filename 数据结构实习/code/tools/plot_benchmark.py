import csv
import math
import os
from collections import defaultdict

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RESULTS = os.path.join(ROOT, "results")

FONT_PATH = r"C:\Windows\Fonts\msyh.ttc"
FONT_BOLD_PATH = r"C:\Windows\Fonts\msyhbd.ttc"


def load_rows(name):
    rows = []
    with open(os.path.join(RESULTS, name), encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            rows.append(row)
    return rows


def draw_line_chart(rows, experiment, title, output_name):
    by_algorithm = defaultdict(list)
    for row in rows:
        if row["experiment"] == experiment:
            by_algorithm[row["algorithm"]].append(
                (int(row["V"]), float(row["median_ms"]))
            )

    algorithms = [
        ("Kruskal", "Kruskal", (37, 99, 235)),
        ("HeapPrim", "HeapPrim", (22, 163, 74)),
        ("DensePrim", "DensePrim", (234, 88, 12)),
    ]

    width, height = 1200, 720
    image = Image.new("RGB", (width, height), "white")
    draw = ImageDraw.Draw(image)
    title_font = ImageFont.truetype(FONT_BOLD_PATH, 28)
    label_font = ImageFont.truetype(FONT_PATH, 18)
    small_font = ImageFont.truetype(FONT_PATH, 14)

    left, right, top, bottom = 120, 1140, 110, 580
    y_min, y_max = 0.05, 200.0
    y_ticks = [0.1, 1.0, 10.0, 100.0]

    def log_y(value):
        return box_top + (math.log(y_max, 10) - math.log(value, 10)) / (
            math.log(y_max, 10) - math.log(y_min, 10)
        ) * (box_bottom - box_top)

    box_left, box_right, box_top, box_bottom = left, right, top, bottom
    draw.rectangle(
        [box_left, box_top, box_right, box_bottom],
        outline=(71, 85, 105),
        width=2,
    )
    draw.text((box_left, 50), title, font=title_font, fill=(30, 41, 59))
    draw.text(
        (box_left, 80),
        "Release/-O2，3 次运行取中位数；纵轴为对数刻度",
        font=small_font,
        fill=(100, 116, 139),
    )
    draw.text(
        (10, 330), "耗时 / ms", font=label_font, fill=(51, 65, 85), anchor="lm"
    )
    draw.text(
        ((box_left + box_right) / 2, height - 28),
        "顶点数 V",
        font=label_font,
        fill=(51, 65, 85),
        anchor="mm",
    )

    for tick in y_ticks:
        y = log_y(tick)
        draw.line([(box_left, y), (box_right, y)], fill=(226, 232, 240), width=1)
        draw.text(
            (box_left - 12, y), f"{tick:g}", font=label_font,
            fill=(51, 65, 85), anchor="rm",
        )

    vertices = sorted({v for values in by_algorithm.values() for v, _ in values})
    count = len(vertices)
    if count == 0:
        return
    x_positions = {}
    for index, vertex in enumerate(vertices):
        x = box_left + (index + 0.5) * (box_right - box_left) / count
        x_positions[vertex] = x
        draw.line([(x, box_bottom), (x, box_bottom + 5)], fill=(71, 85, 105))
        draw.text(
            (x, box_bottom + 12), str(vertex), font=label_font,
            fill=(51, 65, 85), anchor="ma",
        )

    legend_x = box_left + 10
    for index, (key, label, color) in enumerate(algorithms):
        x = legend_x + index * 200
        draw.line([(x, 130), (x + 40, 130)], fill=color, width=4)
        draw.ellipse([(x + 14, 124), (x + 26, 136)], fill=color)
        draw.text((x + 48, 130), label, font=small_font, fill=(51, 65, 85), anchor="lm")

        values = sorted(by_algorithm[key])
        points = [(x_positions[v], log_y(t)) for v, t in values]
        draw.line(points, fill=color, width=3, joint="curve")
        for x, y in points:
            draw.ellipse([(x - 5, y - 5), (x + 5, y + 5)], fill=color)

        for v, t in values:
            x, y = x_positions[v], log_y(t)
            if key == "HeapPrim":
                draw.text(
                    (x, y + 14), f"{t:.3f}", font=small_font, fill=color,
                    anchor="mt",
                )
            else:
                draw.text(
                    (x, y - 12), f"{t:.3f}", font=small_font, fill=color,
                    anchor="ms",
                )

    image.save(os.path.join(RESULTS, output_name))


def main():
    rows = load_rows("benchmark_mst.csv")
    draw_line_chart(
        rows,
        "sparse",
        "稀疏图：Kruskal / HeapPrim / DensePrim 耗时对比（E=3V）",
        "sparse_curve.png",
    )
    draw_line_chart(
        rows,
        "dense",
        "稠密图：Kruskal / HeapPrim / DensePrim 耗时对比（E=V(V-1)/4）",
        "dense_curve.png",
    )
    print("saved sparse_curve.png and dense_curve.png")


if __name__ == "__main__":
    main()
