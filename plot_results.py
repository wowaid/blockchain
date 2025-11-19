# plot_results.py
# Requires: numpy, matplotlib
# Run: python3 plot_results.py
import numpy as np
import matplotlib.pyplot as plt
import math
import glob
import os

# problem domain and PDE params
x0 = 0.0
xL = 3.0
nu = 4.0

# initial function
def u0(x):
    return 9.0*x - x**3

# compute b_n coefficients for sine series on [0,L] with Dirichlet BC
def compute_bn(n, L, Nquad=2000):
    # b_n = (2/L) * integral_0^L u0(x) * sin(n*pi*x/L) dx
    xs = np.linspace(0, L, Nquad+1)
    fx = u0(xs) * np.sin(n * np.pi * xs / L)
    # composite Simpson's rule
    h = L / Nquad
    s = fx[0] + fx[-1] + 4.0*np.sum(fx[1:-1:2]) + 2.0*np.sum(fx[2:-1:2])
    integral = s * h / 3.0
    return (2.0 / L) * integral

def analytical_solution(x_grid, t, Nterms=200):
    L = xL
    u = np.zeros_like(x_grid)
    # compute b_n and accumulate
    for n in range(1, Nterms+1):
        bn = compute_bn(n, L)
        factor = math.exp(-nu * (n*math.pi/L)**2 * t)
        u += bn * factor * np.sin(n * math.pi * x_grid / L)
    return u

# find numerical files produced by the solvers
num_files = sorted(glob.glob("num_*_t*.dat"))
if not num_files:
    print("No numerical data files found (look for num_seq_t*.dat or num_mpi_t*.dat). Run C++ programs first.")
    exit(1)

# group files by time
files_by_time = {}
for f in num_files:
    # expect filename like num_seq_t0.030.dat or num_mpi_t0.030.dat
    basename = os.path.basename(f)
    parts = basename.split("_t")
    if len(parts) < 2: continue
    tstr = parts[1].replace(".dat","")
    try:
        tval = float(tstr)
    except:
        continue
    files_by_time.setdefault(tval, []).append(f)

# For each time, plot results and error
for tval, files in sorted(files_by_time.items()):
    # read numerical data(s) - may have seq and mpi versions; prefer mpi if exists, but plot both
    data_list = []
    labels = []
    for f in files:
        arr = np.loadtxt(f, comments="#")
        xs = arr[:,0]
        us = arr[:,1]
        data_list.append((xs, us))
        labels.append(f.replace(".dat",""))

    # compute analytical on same grid
    xgrid = data_list[0][0]
    u_anal = analytical_solution(xgrid, tval, Nterms=300)

    # Plot numerical vs analytical
    plt.figure(figsize=(8,5))
    plt.plot(xgrid, u_anal, label=f"Analytical (series, t={tval:.3f})", linewidth=2)
    for (xs, us), lab in zip(data_list, labels):
        plt.plot(xs, us, label=f"{lab} (num)")
    plt.xlabel("x")
    plt.ylabel("u(x,t)")
    plt.title(f"Numerical vs Analytical at t = {tval:.3f}")
    plt.legend()
    outname = f"graph_num_vs_anal_t{tval:.3f}.png"
    plt.savefig(outname, dpi=150, bbox_inches="tight")
    print("Saved", outname)
    plt.close()


