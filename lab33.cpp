#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
using namespace std;

// L2-норма ошибки
double compute_L2(const vector<double>& num, const vector<double>& analytic) {
    double sum = 0.0;
    for(size_t i=0;i<num.size();i++)
        sum += (num[i]-analytic[i])*(num[i]-analytic[i]);
    return sqrt(sum/num.size());
}

// Неявная схема (Backward Euler) для 1D уравнения теплопроводности
void implicit_step(vector<double>& u, double dt, double dx) {
    size_t n = u.size();
    vector<double> a(n-2,-dt/(dx*dx)); // поддиагональ
    vector<double> b(n-2,1.0 + 2*dt/(dx*dx)); // диагональ
    vector<double> c(n-2,-dt/(dx*dx)); // наддиагональ
    vector<double> d(n-2); // правая часть

    // формируем RHS
    for(size_t i=1;i<n-1;i++) d[i-1] = u[i];

    // Простейшая TDMA (метод прогонки)
    // прямой ход
    for(size_t i=1;i<n-2;i++) {
        double m = a[i]/b[i-1];
        b[i] -= m*c[i-1];
        d[i] -= m*d[i-1];
    }

    // обратный ход
    vector<double> u_new(n,0.0);
    u_new[0] = 0.0;
    u_new[n-1] = 0.0;
    u_new[n-2] = d[n-3]/b[n-3];
    for(int i=n-4;i>=0;i--)
        u_new[i+1] = (d[i]-c[i]*u_new[i+2])/b[i];

    u = u_new;
}

int main() {
    const int n = 51;
    const double pi = 3.14159265359;
    double dx = 1.0/(n-1);
    double dt = 0.01;
    const int Nt = 200;

    vector<double> x(n), u_explicit(n), u_implicit(n), analytic(n);

    // начальное условие
    for(int i=0;i<n;i++) {
        x[i] = i*dx;
        u_explicit[i] = sin(pi*i*dx);
        u_implicit[i] = u_explicit[i];
    }

    ofstream fout("errors.csv");
    fout << "t,L2_explicit,L2_implicit" << endl;

    double t = 0.0;
    for(int step=1; step<=Nt; step++) {
        t += dt;

        // --- явная схема ---
        vector<double> u_new = u_explicit;
        for(int i=1;i<n-1;i++)
            u_new[i] = u_explicit[i] + dt*( (u_explicit[i+1]-2*u_explicit[i]+u_explicit[i-1])/(dx*dx) );
        u_explicit = u_new;

        // --- неявная схема ---
        implicit_step(u_implicit, dt, dx);

        // аналитическое решение
        for(int i=0;i<n;i++)
            analytic[i] = exp(-pi*pi*t)*sin(pi*i*dx);

        // L2 ошибки
        double err_exp = compute_L2(u_explicit, analytic);
        double err_imp = compute_L2(u_implicit, analytic);

        cout << "t=" << t << " L2 explicit=" << err_exp << " L2 implicit=" << err_imp << endl;

        fout << t << "," << err_exp << "," << err_imp << endl;
    }

    fout.close();
    cout << "Ошибки сохранены в errors.csv" << endl;
    return 0;
}
