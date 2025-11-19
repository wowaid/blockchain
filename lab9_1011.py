import pandas as pd
import matplotlib.pyplot as plt

path = "/Users/aidana/Desktop/batttt/"

files = [
    ("solution_t_0.030000.txt", 0.03),
    ("solution_t_0.080000.txt", 0.08),
    ("solution_t_0.300000.txt", 0.3)
]

for fname, t in files:
    full_path = path + fname

    data = pd.read_csv(full_path, sep=r"\s+", names=["x", "U_num", "U_an"], comment="#")

    plt.figure(figsize=(8, 5))
    plt.plot(data["x"], data["U_num"], 'r-', label="Численное решение", linewidth=2)
    plt.plot(data["x"], data["U_an"], 'b--', label="Аналитическое решение", linewidth=2)
    plt.title(f"Сравнение решений при t = {t} с")
    plt.xlabel("x")
    plt.ylabel("U(x,t)")
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    plt.savefig(f"solution_comparison_t{t:.3f}.png", dpi=300)
    plt.close()

    error = abs(data["U_num"] - data["U_an"])
    plt.figure(figsize=(8, 5))
    plt.plot(data["x"], error, 'k-', linewidth=2)
    plt.title(f"Ошибка при t = {t} с")
    plt.xlabel("x")
    plt.ylabel("|U_num - U_an|")
    plt.grid(True)
    plt.tight_layout()
    plt.savefig(f"error_t{t:.3f}.png", dpi=300)
    plt.close()

    print(f" Сохранены графики для t = {t} с")

print("Готово! Графики в пнг в папке где-то")
