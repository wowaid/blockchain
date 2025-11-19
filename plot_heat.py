import numpy as np
import matplotlib.pyplot as plt
from math import sin, pi, exp, cos

# === Функция аналитического решения ===
def analytical_solution(x, t, terms=100):
    """Аналитическое решение через Фурье-серию"""
    L = 3.0
    nu = 4.0
    U = np.zeros_like(x)
    for n in range(1, terms + 1):
        # Вычисляем коэффициент B_n аналитически (интеграл вручную)
        # B_n = (2/L) * ∫ (9x - x^3) * sin(nπx/L) dx от 0 до L
        # Решение интеграла:
        npiL = n * pi / L
        term1 = 9 * ( (L * sin(npiL) / npiL) - ( (1 - cos(npiL)) / (npiL)**2 ) )
        term2 = (L**3 * sin(npiL) / npiL) - 3 * (L**2 * (1 - cos(npiL)) / (npiL)**2) \
                + 6 * (L * sin(npiL) / (npiL)**3) - 6 * ((1 - cos(npiL)) / (npiL)**4)
        Bn = (2 / L) * (term1 - term2)
        U += Bn * np.exp(-nu * (npiL)**2 * t) * np.sin(npiL * x)
    return U

# === Загружаем численное решение ===
filename = "num_mpi_t0.300.dat"   # <-- можно поменять на любой из созданных файлов
data = np.loadtxt(filename, comments='#')
x = data[:, 0]
u_num = data[:, 1]

# === Аналитическое решение ===
t = 0.3
u_an = analytical_solution(x, t, terms=50)

# === Погрешность ===
error = np.abs(u_an - u_num)

# === График 1: Численное и аналитическое решения ===
plt.figure(figsize=(8,5))
plt.plot(x, u_num, 'r-', label='Численное решение (MPI)')
plt.plot(x, u_an, 'b--', label='Аналитическое решение')
plt.xlabel('x')
plt.ylabel('U(x,t)')
plt.title(f'Сравнение решений при t={t}')
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.savefig("comparison_t{:.3f}.png".format(t))
plt.show()

# === График 2: Погрешность ===
plt.figure(figsize=(8,5))
plt.plot(x, error, 'k-')
plt.xlabel('x')
plt.ylabel('|U_analytical - U_numerical|')
plt.title(f'Погрешность при t={t}')
plt.grid(True)
plt.tight_layout()
plt.savefig("error_t{:.3f}.png".format(t))
plt.show()
