import matplotlib.pyplot as plt
import pandas as pd
import glob
import os

os.makedirs("plots", exist_ok=True)

files = sorted(glob.glob("burgers_solution_t*.txt"))

for filename in files:
    t = filename.split("_t")[-1].replace(".txt", "")

    data = pd.read_csv(filename, delim_whitespace=True, comment='#',
                       names=["x", "u_numerical", "u_analytical", "error"])
    
    plt.figure(figsize=(9, 5))
    plt.plot(data["x"], data["u_numerical"], 'r--', linewidth=2, label="Численное решение")
    plt.plot(data["x"], data["u_analytical"], 'b-', linewidth=2, label="Аналитическое решение")
    plt.xlabel("x")
    plt.ylabel("u(x, t)")
    plt.title(f"Сравнение при t = {t}")
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    
    out_path_solution = os.path.join("plots", f"burgers_solution_t{t}.png")
    plt.savefig(out_path_solution, dpi=300)
    plt.show()
    print(f" График решений сохранён: {out_path_solution}")

    plt.figure(figsize=(9, 4))
    plt.plot(data["x"], data["error"], 'm-', linewidth=2)
    plt.xlabel("x")
    plt.ylabel("|Ошибка|")
    plt.title(f"Ошибка между численным и аналитическим решениями (t = {t})")
    plt.grid(True)
    plt.tight_layout()

    out_path_error = os.path.join("plots", f"burgers_error_t{t}.png")
    plt.savefig(out_path_error, dpi=300)
    plt.show()
    print(f"График ошибки сохранён: {out_path_error}\n")
