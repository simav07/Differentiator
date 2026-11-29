import os
import numpy as np
import sympy as sp
from sympy.parsing.latex import parse_latex
import matplotlib
import matplotlib.pyplot as plt

matplotlib.use('Agg')

# -------------------------------------------------
# Parameters
# -------------------------------------------------

FOLDER = "graphs"

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
OUTPUT_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", FOLDER))

FILENAME = "..."

TEX_FORMULA = r"..."
VAR_NAME = "..."
X_RANGE = (-15, 15)

# ------------------------------------------------

CreateGraph(TEX_FORMULA, VAR_NAME, X_RANGE, OUTPUT_DIR, FILENAME)

def CreateGraph(tex_str, var_name, x_range, out_dir, filename):

    try:
        expr = parse_latex(tex_str)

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
        print(f"Ошибка при построении графика для '{tex_str}': {e}")
