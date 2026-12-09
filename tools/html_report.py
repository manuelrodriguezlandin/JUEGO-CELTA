"""Small helpers to build self-contained HTML reports with SVG charts.

Used by the analysis tools (tools/demografia.py) and, later, by the simulation
reports (H1.7). Standard library only; the output is a single .html file with
inline CSS, SVG and a few lines of JavaScript for hover tooltips, readable in
any browser, light or dark.

Colour roles follow a validated categorical palette (slot 1 blue, slot 2 orange,
checked for colour-blind separation in light and dark mode). Text never uses the
series colour; every chart has a legend or direct labels and a data table.
"""

from __future__ import annotations

import html
import json
from dataclasses import dataclass, field

SERIES_SLOTS = ("--series-1", "--series-2")

_CSS = """
:root { color-scheme: light;
  --surface: #ffffff; --surface-2: #f6f6f4; --text: #191919; --text-2: #666666;
  --grid: #e6e6e6; --axis: #b8b8b8; --series-1: #257de0; --series-2: #f47230;
  --div-neg: #2370cd; --div-mid: #efefef; --div-pos: #ec4647; --accent-border: #191919; }
@media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) { color-scheme: dark;
  --surface: #191919; --surface-2: #232323; --text: #efefef; --text-2: #9c9c9c;
  --grid: #303030; --axis: #555555; --series-1: #338ced; --series-2: #e76624;
  --div-neg: #338ced; --div-mid: #383838; --div-pos: #eb6263; --accent-border: #efefef; } }
:root[data-theme="dark"] { color-scheme: dark;
  --surface: #191919; --surface-2: #232323; --text: #efefef; --text-2: #9c9c9c;
  --grid: #303030; --axis: #555555; --series-1: #338ced; --series-2: #e76624;
  --div-neg: #338ced; --div-mid: #383838; --div-pos: #eb6263; --accent-border: #efefef; }
* { box-sizing: border-box; }
body { margin: 0; background: var(--surface); color: var(--text);
  font: 16px/1.5 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }
main { max-width: 860px; margin: 0 auto; padding: 24px 16px 48px; }
h1 { font-size: 1.6rem; margin: 0 0 4px; } h2 { font-size: 1.2rem; margin: 32px 0 4px; }
.sub { color: var(--text-2); margin: 0 0 16px; }
p { margin: 8px 0; } .note { color: var(--text-2); font-size: .9rem; }
.tiles { display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: 12px; margin: 16px 0; }
.tile { background: var(--surface-2); border-radius: 8px; padding: 12px 16px; }
.tile .label { color: var(--text-2); font-size: .85rem; }
.tile .value { font-size: 2rem; font-weight: 650; line-height: 1.2; font-variant-numeric: tabular-nums; }
.tile .detail { font-size: .9rem; }
.chart-scroll { overflow-x: auto; margin: 8px 0; }
.chart { position: relative; min-width: 520px; }
.chart svg { width: 100%; height: auto; display: block; overflow: visible; }
.chart text { fill: var(--text-2); font-size: 12px; }
.chart .end-label { fill: var(--text); font-size: 13px; }
.legend { display: flex; flex-wrap: wrap; gap: 16px; font-size: .9rem; margin: 4px 0; }
.legend span::before { content: ""; display: inline-block; width: 18px; height: 0; margin-right: 6px;
  vertical-align: middle; border-top: 3px solid var(--c); }
.legend span.dashed::before { border-top-style: dashed; }
.tip { position: absolute; pointer-events: none; background: var(--surface); color: var(--text);
  border: 1px solid var(--axis); border-radius: 6px; padding: 6px 8px; font-size: .85rem;
  white-space: nowrap; opacity: 0; transition: opacity .1s; box-shadow: 0 2px 8px rgba(0,0,0,.15); }
.tip b { font-variant-numeric: tabular-nums; }
.tip i { display: inline-block; width: 10px; height: 3px; margin-right: 6px; vertical-align: middle; }
table { border-collapse: collapse; width: 100%; font-variant-numeric: tabular-nums; margin: 8px 0; }
th, td { padding: 6px 8px; text-align: right; border-bottom: 1px solid var(--grid); }
td { white-space: nowrap; }
th:first-child, td:first-child { text-align: left; }
th { color: var(--text-2); font-weight: 600; font-size: .9rem; }
td.mark { outline: 2px solid var(--accent-border); outline-offset: -2px; font-weight: 650; }
details { margin: 8px 0; } summary { cursor: pointer; color: var(--text-2); }
.scroll { overflow-x: auto; }
"""

_JS = """
document.querySelectorAll('.chart[data-series]').forEach(function (box) {
  var d = JSON.parse(box.dataset.series), svg = box.querySelector('svg'),
      tip = box.querySelector('.tip'), cross = svg.querySelector('.cross'),
      dots = svg.querySelectorAll('.dot'), hit = svg.querySelector('.hit');
  function show(ev) {
    var pt = svg.createSVGPoint(); pt.x = ev.clientX; pt.y = ev.clientY;
    var p = pt.matrixTransform(svg.getScreenCTM().inverse());
    var i = Math.round((p.x - d.x0) / (d.x1 - d.x0) * (d.xs.length - 1));
    i = Math.max(0, Math.min(d.xs.length - 1, i));
    var x = d.x0 + (d.x1 - d.x0) * i / (d.xs.length - 1);
    cross.setAttribute('x1', x); cross.setAttribute('x2', x); cross.style.opacity = 1;
    var rows = ['<div>' + d.xlabel + ' ' + d.xs[i] + '</div>'];
    d.series.forEach(function (s, k) {
      dots[k].setAttribute('cx', x); dots[k].setAttribute('cy', s.py[i]); dots[k].style.opacity = 1;
      rows.push('<div><i style="background:var(' + s.color + ')"></i>' + s.name + ': <b>' + s.fmt[i] + '</b></div>');
    });
    tip.innerHTML = rows.join('');
    var r = box.getBoundingClientRect(), left = ev.clientX - r.left + 12;
    if (left + tip.offsetWidth > r.width) left = ev.clientX - r.left - tip.offsetWidth - 12;
    tip.style.left = Math.max(0, left) + 'px'; tip.style.top = (ev.clientY - r.top - 10) + 'px';
    tip.style.opacity = 1;
  }
  function hide() { tip.style.opacity = 0; cross.style.opacity = 0;
    dots.forEach(function (c) { c.style.opacity = 0; }); }
  hit.addEventListener('pointermove', show); hit.addEventListener('pointerleave', hide);
});
"""


@dataclass
class Series:
    name: str
    ys: list[float]
    slot: int = 0                 # index into SERIES_SLOTS
    dashed: bool = False          # secondary encoding besides colour
    fmt: str = "{:.0f}"           # value format in tooltip and table


@dataclass
class LineChart:
    xs: list[float]
    series: list[Series]
    x_label: str
    y_label: str
    y_min: float = 0.0
    y_max: float | None = None
    y_ticks: list[float] = field(default_factory=list)
    x_ticks: list[float] = field(default_factory=list)
    y_tick_fmt: str = "{:.0f}"
    x_tick_fmt: str = "{:.0f}"


def _esc(text: str) -> str:
    return html.escape(text, quote=True)


def line_chart(chart: LineChart, end_labels: bool = True) -> str:
    """SVG line chart with recessive grid, direct end labels and hover tooltip."""
    width, height = 640, 300
    left, right, top, bottom = 48, 150 if end_labels else 16, 12, 40
    x0, x1, y0, y1 = left, width - right, top, height - bottom
    xmin, xmax = chart.xs[0], chart.xs[-1]
    ymax = chart.y_max if chart.y_max is not None else max(max(s.ys) for s in chart.series)

    def sx(x: float) -> float:
        return x0 + (x - xmin) / (xmax - xmin) * (x1 - x0)

    def sy(y: float) -> float:
        y = min(max(y, chart.y_min), ymax)
        return y1 - (y - chart.y_min) / (ymax - chart.y_min) * (y1 - y0)

    parts = [f'<svg viewBox="0 0 {width} {height}" role="img" aria-label="{_esc(chart.y_label)}">']
    for t in chart.y_ticks:
        y = sy(t)
        parts.append(f'<line x1="{x0}" x2="{x1}" y1="{y:.1f}" y2="{y:.1f}" stroke="var(--grid)" stroke-width="1"/>')
        parts.append(f'<text x="{x0 - 8}" y="{y + 4:.1f}" text-anchor="end">{_esc(chart.y_tick_fmt.format(t))}</text>')
    parts.append(f'<line x1="{x0}" x2="{x1}" y1="{y1}" y2="{y1}" stroke="var(--axis)" stroke-width="1"/>')
    for t in chart.x_ticks:
        x = sx(t)
        parts.append(f'<text x="{x:.1f}" y="{y1 + 18}" text-anchor="middle">{_esc(chart.x_tick_fmt.format(t))}</text>')
    parts.append(f'<text x="{(x0 + x1) / 2:.1f}" y="{height - 4}" text-anchor="middle">{_esc(chart.x_label)}</text>')

    payload = {"x0": x0, "x1": x1, "xs": [chart.x_tick_fmt.format(x) for x in chart.xs],
               "xlabel": chart.x_label, "series": []}
    label_ys: list[float] = []
    for s in chart.series:
        color = SERIES_SLOTS[s.slot]
        pts = " ".join(f"{sx(x):.1f},{sy(y):.1f}" for x, y in zip(chart.xs, s.ys))
        dash = ' stroke-dasharray="6 4"' if s.dashed else ""
        parts.append(f'<polyline points="{pts}" fill="none" stroke="var({color})" stroke-width="2" '
                     f'stroke-linejoin="round" stroke-linecap="round"{dash}/>')
        payload["series"].append({"name": s.name, "color": color,
                                  "py": [round(sy(y), 1) for y in s.ys],
                                  "fmt": [s.fmt.format(y) for y in s.ys]})
        label_ys.append(sy(s.ys[-1]))
    if end_labels:
        # Keep end labels at least 16 px apart.
        order = sorted(range(len(label_ys)), key=lambda k: label_ys[k])
        placed: list[float] = []
        for k in order:
            y = label_ys[k]
            if placed and y - placed[-1] < 16:
                y = placed[-1] + 16
            placed.append(y)
            s = chart.series[k]
            parts.append(f'<text class="end-label" x="{x1 + 8}" y="{y + 4:.1f}">'
                         f'{_esc(s.name)} · {_esc(s.fmt.format(s.ys[-1]))}</text>')
    parts.append(f'<line class="cross" x1="0" x2="0" y1="{y0}" y2="{y1}" stroke="var(--axis)" '
                 f'stroke-width="1" style="opacity:0"/>')
    for s in chart.series:
        parts.append(f'<circle class="dot" r="4" cx="0" cy="0" fill="var({SERIES_SLOTS[s.slot]})" '
                     f'stroke="var(--surface)" stroke-width="2" style="opacity:0"/>')
    parts.append(f'<rect class="hit" x="{x0}" y="{y0}" width="{x1 - x0}" height="{y1 - y0}" fill="transparent"/>')
    parts.append("</svg>")

    legend = ""
    if len(chart.series) >= 2:
        legend = '<div class="legend">' + "".join(
            f'<span class="{"dashed" if s.dashed else ""}" style="--c:var({SERIES_SLOTS[s.slot]})">'
            f'{_esc(s.name)}</span>' for s in chart.series) + "</div>"
    data = _esc(json.dumps(payload, ensure_ascii=False))
    table = data_table([chart.x_label] + [s.name for s in chart.series],
                       [[chart.x_tick_fmt.format(x)] + [s.fmt.format(s.ys[i]) for s in chart.series]
                        for i, x in enumerate(chart.xs)])
    return (f'{legend}<div class="chart-scroll"><div class="chart" data-series="{data}">{"".join(parts)}'
            f'<div class="tip"></div></div></div>'
            f'<details><summary>Ver los datos en tabla</summary><div class="scroll">{table}</div></details>')


def pyramid_chart(groups: list[str], left: list[float], right: list[float],
                  left_name: str, right_name: str, unit: str = "personas") -> str:
    """Population pyramid: one horizontal bar per age group, left and right of a
    shared axis (slot 1 left, slot 2 right). Oldest group on top. Each bar has a
    native hover tooltip; a legend and a data table travel with the chart."""
    width, row, gap = 640, 18, 2
    top, bottom, mid_gap = 8, 28, 56
    n = len(groups)
    height = top + n * (row + gap) + bottom
    half = (width - mid_gap) / 2
    peak = max(max(left), max(right), 1)

    parts = [f'<svg viewBox="0 0 {width} {height}" role="img" aria-label="Pirámide de población">']
    cx_left, cx_right = half, half + mid_gap
    for i, label in enumerate(reversed(groups)):
        k = n - 1 - i
        y = top + i * (row + gap)
        wl = left[k] / peak * (half - 8)
        wr = right[k] / peak * (half - 8)
        parts.append(f'<text x="{width / 2:.1f}" y="{y + row - 5}" text-anchor="middle">{_esc(label)}</text>')
        if wl > 0:
            parts.append(f'<rect x="{cx_left - wl:.1f}" y="{y}" width="{wl:.1f}" height="{row}" rx="2" '
                         f'fill="var({SERIES_SLOTS[0]})"><title>{_esc(left_name)}, {_esc(label)}: '
                         f'{left[k]:.0f} {unit}</title></rect>')
        if wr > 0:
            parts.append(f'<rect x="{cx_right:.1f}" y="{y}" width="{wr:.1f}" height="{row}" rx="2" '
                         f'fill="var({SERIES_SLOTS[1]})"><title>{_esc(right_name)}, {_esc(label)}: '
                         f'{right[k]:.0f} {unit}</title></rect>')
    base = top + n * (row + gap) + 16
    parts.append(f'<text x="{cx_left:.1f}" y="{base}" text-anchor="end">{_esc(left_name)} ←</text>')
    parts.append(f'<text x="{cx_right:.1f}" y="{base}">→ {_esc(right_name)}</text>')
    parts.append("</svg>")
    legend = ('<div class="legend">'
              f'<span style="--c:var({SERIES_SLOTS[0]})">{_esc(left_name)}</span>'
              f'<span style="--c:var({SERIES_SLOTS[1]})">{_esc(right_name)}</span></div>')
    table = data_table(["Edad", left_name, right_name],
                       [[g, f"{a:.0f}", f"{b:.0f}"] for g, a, b in zip(groups, left, right)])
    return (f'{legend}<div class="chart-scroll"><div class="chart">{"".join(parts)}</div></div>'
            f'<details><summary>Ver los datos en tabla</summary><div class="scroll">{table}</div></details>')


def data_table(header: list[str], rows: list[list[str]], marked: set[tuple[int, int]] | None = None,
               cell_styles: dict[tuple[int, int], str] | None = None) -> str:
    marked = marked or set()
    cell_styles = cell_styles or {}
    out = ["<table><thead><tr>", "".join(f"<th>{_esc(h)}</th>" for h in header), "</tr></thead><tbody>"]
    for r, row in enumerate(rows):
        cells = []
        for c, value in enumerate(row):
            cls = ' class="mark"' if (r, c) in marked else ""
            style = f' style="{cell_styles[(r, c)]}"' if (r, c) in cell_styles else ""
            cells.append(f"<td{cls}{style}>{_esc(value)}</td>")
        out.append("<tr>" + "".join(cells) + "</tr>")
    out.append("</tbody></table>")
    return "".join(out)


def tile(label: str, value: str, detail: str) -> str:
    return (f'<div class="tile"><div class="label">{_esc(label)}</div>'
            f'<div class="value">{_esc(value)}</div><div class="detail">{_esc(detail)}</div></div>')


def page(title: str, subtitle: str, body: str) -> str:
    return ("<!doctype html><html lang=\"es\"><head><meta charset=\"utf-8\">"
            "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
            f"<title>{_esc(title)}</title><style>{_CSS}</style></head><body><main>"
            f"<h1>{_esc(title)}</h1><p class=\"sub\">{_esc(subtitle)}</p>{body}"
            f"</main><script>{_JS}</script></body></html>")
