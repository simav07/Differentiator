import argparse
import os
import sys
from pathlib import Path
import matplotlib

import numpy as np
import sympy as sp
from sympy.parsing.latex import parse_latex
matplotlib.use('Agg')
import matplotlib.pyplot as plt

# -------------------------------------------------
# Parameters
# -------------------------------------------------

FOLDER = "plots"

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
OUTPUT_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", FOLDER))

X_RANGE = (-2, 2)
Y_RANGE = (-5, 5)
DELTA = 0.08

LATEX_E = r"\mathrm{e}"

LATEX_FUNCTIONS = {
    "sin": r"\sin",
    "cos": r"\cos",
    "tg": r"\tan",
    "ctg": r"\cot",
    "arcsin": r"\arcsin",
    "arccos": r"\arccos",
    "arctg": r"\arctan",
    "exp": r"\exp",
}

# ------------------------------------------------

def ParseArguments(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("picture_name")
    parser.add_argument("formula_path", type=Path)
    parser.add_argument("derivative_path", type=Path)
    parser.add_argument("--diffvar", default="x")
    parser.add_argument("--graph", action="store_true")
    parser.add_argument("--tang", type=float)
    parser.add_argument("--tailor", type=Path)
    return parser.parse_args(argv)

def ParseTexFormula(tex_str):
    tex_str = tex_str.replace(LATEX_E, r"(\exp(1))")
    for name, command in LATEX_FUNCTIONS.items():
        tex_str = tex_str.replace(r"\operatorname{" + name + "}", command)
    return parse_latex(tex_str)

def CreateGraph(tex_str, derivative_tex, var_name, x_range, out_dir, filename, tangent_point=None, tailor_tex=None):

    var_symbol = sp.Symbol(var_name)
    expr = ParseTexFormula(tex_str)
    f = sp.lambdify(var_symbol, expr, modules=['numpy'])

    x_vals = np.linspace(x_range[0], x_range[1], 4000)
    y_vals = f(x_vals)
    
    if np.isscalar(y_vals):
        y_vals = np.full_like(x_vals, y_vals)

    fig, (ax, ax_zoomed) = plt.subplots(2, 1, figsize=(15, 9))

    ax.plot(x_vals, y_vals, label=f"$f({var_name}) = {tex_str}$", color='#1f77b4', linewidth=3)

    ax.set_xlim(x_range)
    ax.set_ylim(Y_RANGE)
    ax.set_title(f"График: ${tex_str}$", fontsize=14)
    ax.set_xlabel(f"${var_name}$", fontsize=12)
    ax.set_ylabel(f"$f({var_name})$", fontsize=12)
    ax.legend(fontsize=12)
    ax.grid(True, linestyle='--', alpha=0.6)

    ax_zoomed.plot(x_vals, y_vals, label=f"$f({var_name} = {tex_str})$", color="#1f77b4", linewidth=3)
    zoom_point = tangent_point if tangent_point is not None else 0
    zoom_value = f(zoom_point)
    ax_zoomed.set_xlim(zoom_point - DELTA, zoom_point + DELTA)
    ax_zoomed.set_ylim(zoom_value - DELTA, zoom_value + DELTA)
    ax_zoomed.set_title("Некоторая дельта окрестность точки касания")
    ax_zoomed.grid(True, linestyle="--", alpha=0.6)

    if tangent_point is not None:
        derivative_expr = ParseTexFormula(derivative_tex)
        derivative = sp.lambdify(var_symbol, derivative_expr, modules=['numpy'])
        t_vals = f(tangent_point) + derivative(tangent_point) * (x_vals - tangent_point) # broadcasting
        ax.plot(x_vals, t_vals, label=f"Касательная при ${var_name} = {tangent_point:g}$", color="green", linewidth=1.5)
        ax_zoomed.plot(x_vals, t_vals, label=f"Касательная при ${var_name} = {tangent_point:g}$", color="green", linewidth=1.5)
        ax_zoomed.plot(tangent_point, f(tangent_point), marker='o', color='red', markersize=6)
        ax.plot(tangent_point, f(tangent_point), marker='o', color='red', markersize=5)

    if tailor_tex is not None:
        tailor_expr = ParseTexFormula(tailor_tex)
        tailor = sp.lambdify(var_symbol, tailor_expr, modules=['numpy'])
        tailor_y_vals = np.broadcast_to(tailor(x_vals), x_vals.shape)
        ax_zoomed.plot(x_vals, tailor_y_vals, label="Mr. Тайлер", color="red",
                       linestyle="--", linewidth=2)

    ax_zoomed.legend(fontsize=12)

    os.makedirs(out_dir, exist_ok=True)
    full_path = os.path.join(out_dir, filename)

    fig.subplots_adjust(hspace=0.45)

    plt.savefig(full_path, dpi=300, bbox_inches='tight')
    plt.close(fig)
    
    print(f"Image saved: {full_path}")

    return True


args = ParseArguments()

if not args.graph and args.tang is None:
    sys.exit(0)

tex_formula    = args.formula_path.read_text(encoding="utf-8").strip()
tex_derivative = args.derivative_path.read_text(encoding="utf-8").strip()
tex_tailor     = args.tailor.read_text(encoding="utf-8").strip() if args.tailor is not None else None

if not CreateGraph(tex_formula, tex_derivative, args.diffvar, X_RANGE, OUTPUT_DIR, args.picture_name, args.tang, tex_tailor):
    sys.exit(1)
