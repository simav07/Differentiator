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

LATEX_FUNCTIONS = {
    "sin": r"\sin",
    "cos": r"\cos",
    "tg": r"\tan",
    "ctg": r"\cot",
    "arcsin": r"\arcsin",
    "arccos": r"\arccos",
    "arctg": r"\arctan",
}

# ------------------------------------------------

def ParseArguments(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("picture_name")
    parser.add_argument("formula_path", type=Path)
    parser.add_argument("--diffvar", default="x")
    parser.add_argument("--graph", action="store_true")
    parser.add_argument("--tang", action="store_true")
    return parser.parse_args(argv)

def CreateGraph(tex_str, var_name, x_range, out_dir, filename):

    try:

        sympy_tex = tex_str
        for name, command in LATEX_FUNCTIONS.items():
            sympy_tex = sympy_tex.replace(r"\operatorname{" + name + "}", command)
        
        expr = parse_latex(sympy_tex)

        var_symbol = sp.Symbol(var_name)
        f = sp.lambdify(var_symbol, expr, modules=['numpy'])

        x_vals = np.linspace(x_range[0], x_range[1], 1000)
        y_vals = f(x_vals)

        if np.isscalar(y_vals):
            y_vals = np.full_like(x_vals, y_vals)

        fig, ax = plt.subplots(figsize=(10, 6))
        ax.plot(x_vals, y_vals, label=f"$f({var_name}) = {tex_str}$", color='#1f77b4', linewidth=2)

        ax.axhline(0, color='black', linewidth=1)
        ax.axvline(0, color='black', linewidth=1)
        ax.grid(True, linestyle='--', alpha=0.6)

        ax.set_title(f"График: ${tex_str}$", fontsize=14)
        ax.set_xlabel(f"${var_name}$", fontsize=12)
        ax.set_ylabel(f"$f({var_name})$", fontsize=12)
        ax.legend(fontsize=12)

        os.makedirs(out_dir, exist_ok=True)
        full_path = os.path.join(out_dir, filename)
        
        plt.savefig(full_path, dpi=300, bbox_inches='tight')
        plt.close(fig)
        
        print(f"Успешно сохранено: {full_path}")

    except Exception as e:
        print(f"Ошибка при построении графика для '{tex_str}': {e}", file=sys.stderr)
        return False

    return True


args = ParseArguments()
if args.tang:
    print("Построение касательной пока не реализовано.", file=sys.stderr)
    sys.exit(1)
if not args.graph:
    sys.exit(0)

try:
    tex_formula = args.formula_path.read_text(encoding="utf-8").strip()
except (OSError, UnicodeError) as error:
    print(f"Не удалось прочитать {args.formula_path}: {error}", file=sys.stderr)
    sys.exit(1)

if not CreateGraph(tex_formula, args.diffvar, X_RANGE, OUTPUT_DIR, args.picture_name):
    sys.exit(1)
