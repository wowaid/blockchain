#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>

using namespace std;

int main() {
    // параметры задачи
    const int N = 101;        // число узлов
    const double c = 1.0;     // скорость переноса
    const double L = 1.0;     // длина области
    const double dx = L / (N - 1);
    const double dt = 0.005;
    const double T = 1.0;     // конечное время
    const int steps = T / dt;
    const double lambda = c * dt / dx;

    // сетки
    vector<double> u_exp(N), u_imp(N), u_new(N), rhs(N), exact(N);
    vector<vector<double>> A(N, vector<double>(N, 0.0)); // матрица для implicit

    // начальное условие: sin(2πx)
    for (int i = 0; i < N; i++) {
        double x = i * dx;
        u_exp[i] = sin(2.0 * M_PI * x);
        u_imp[i] = u_exp[i];
    }

    //implicit
    for (int i = 0; i < N; i++) {
        A[i][i] = 1.0 + lambda;
        if (i > 0) A[i][i - 1] = -lambda;
        else A[i][N - 1] = -lambda; // периодичность
    }

    // шаги по времени
    for (int n = 0; n < steps; n++) {
        u_new = u_exp;
        for (int i = 0; i < N; i++) {
            int im1 = (i - 1 + N) % N; // левый сосед с периодичностью
            u_new[i] = u_exp[i] - lambda * (u_exp[i] - u_exp[im1]);
        }
        u_exp = u_new;

        rhs = u_imp;
        // прямой ход Гаусса
        vector<vector<double>> M = A;
        vector<double> b = rhs;
        for (int k = 0; k < N; k++) {
            double diag = M[k][k];
            for (int j = k; j < N; j++) M[k][j] /= diag;
            b[k] /= diag;
            for (int i = k + 1; i < N; i++) {
                double factor = M[i][k];
                for (int j = k; j < N; j++) M[i][j] -= factor * M[k][j];
                b[i] -= factor * b[k];
            }
        }
        // обратный ход
        for (int i = N - 1; i >= 0; i--) {
            u_imp[i] = b[i];
            for (int j = i + 1; j < N; j++) u_imp[i] -= M[i][j] * u_imp[j];
        }
    }

    // аналитическое решение в момент T
    for (int i = 0; i < N; i++) {
        double x = i * dx;
        exact[i] = sin(2.0 * M_PI * (x - c * T));
    }

    // вывод
    ofstream f1("explicit.dat"), f2("implicit.dat"), f3("exact.dat");
    for (int i = 0; i < N; i++) {
        double x = i * dx;
        f1 << x << " " << u_exp[i] << "\n";
        f2 << x << " " << u_imp[i] << "\n";
        f3 << x << " " << exact[i] << "\n";
    }

    cout << "Файлы explicit.dat, implicit.dat, exact.dat сохранены.\n";
    return 0;
}
