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

X_RANGE = (-15, 15)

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
    return parser.parse_args(argv)

def ParseTexFormula(tex_str):
    tex_str = tex_str.replace(LATEX_E, r"(\exp(1))")
    for name, command in LATEX_FUNCTIONS.items():
        tex_str = tex_str.replace(r"\operatorname{" + name + "}", command)
    return parse_latex(tex_str)


def CreateGraph(tex_str, derivative_tex, var_name, x_range, out_dir, filename, tangent_point=None):

    try:
        var_symbol = sp.Symbol(var_name)
        expr = ParseTexFormula(tex_str)
        f = sp.lambdify(var_symbol, expr, modules=['numpy'])

        x_vals = np.linspace(x_range[0], x_range[1], 1000)
        y_vals = f(x_vals)
        if not np.all(np.isfinite(y_vals)):
            raise ValueError("Function has non-finite values in the plot range")

        if np.isscalar(y_vals):
            y_vals = np.full_like(x_vals, y_vals)

        fig, ax = plt.subplots(figsize=(10, 6))
        ax.plot(x_vals, y_vals, label=f"$f({var_name}) = {tex_str}$", color='#1f77b4', linewidth=2)
        
        if tangent_point is not None:
            derivative_expr = ParseTexFormula(derivative_tex)
            derivative = sp.lambdify(var_symbol, derivative_expr, modules=['numpy'])
            t_vals = f(tangent_point) + derivative(tangent_point) * (x_vals - tangent_point) # broadcasting
            ax.plot(x_vals, t_vals, label=f"Касательная при ${var_name} = {tangent_point:g}$", color="red", linewidth=2)

        ax.axhline(0, color='black', linewidth=1)
        ax.axvline(0, color='black', linewidth=1)
        ax.set_xlim(x_range)
        ax.grid(True, linestyle='--', alpha=0.6)

        ax.set_title(f"График: ${tex_str}$", fontsize=14)
        ax.set_xlabel(f"${var_name}$", fontsize=12)
        ax.set_ylabel(f"$f({var_name})$", fontsize=12)
        ax.legend(fontsize=12)

        os.makedirs(out_dir, exist_ok=True)
        full_path = os.path.join(out_dir, filename)
        
        plt.savefig(full_path, dpi=300, bbox_inches='tight')
        plt.close(fig)
        
        print(f"Image saved: {full_path}")

    except Exception as e:
        print(f"Error of building a plot for '{tex_str}': {e}", file=sys.stderr)
        return False

    return True


args = ParseArguments()
if not args.graph and args.tang is None:
    sys.exit(0)

tex_formula = args.formula_path.read_text(encoding="utf-8").strip()
tex_derivative = args.derivative_path.read_text(encoding="utf-8").strip()

if not CreateGraph(tex_formula, tex_derivative, args.diffvar, X_RANGE, OUTPUT_DIR, args.picture_name, args.tang):
    sys.exit(1)
