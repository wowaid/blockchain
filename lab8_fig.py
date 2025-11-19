import matplotlib.pyplot as plt
import pandas as pd

data = pd.read_csv("sol.txt", delim_whitespace=True, comment='#', names=["x", "u_numerical", "u_analytical"])

plt.figure(figsize=(8,5))
plt.plot(data["x"], data["u_numerical"], 'r-', label="Численное решение", linewidth=2)
plt.plot(data["x"], data["u_analytical"], 'b--', label="Аналитическое решение", linewidth=2)

plt.xlabel("x", fontsize=12)
plt.ylabel("u(x)", fontsize=12)
plt.title("Сравнение численного и аналитического решений", fontsize=14)
plt.legend()
plt.grid(True)
plt.tight_layout()

plt.show()
