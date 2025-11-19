#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
using namespace std;

// функция для вычисления L2 ошибки
double compute_L2(const vector<double>& num, const vector<double>& analytic) {
    double sum = 0.0;
    for(size_t i=0;i<num.size();i++)
        sum += (num[i]-analytic[i])*(num[i]-analytic[i]);
    return sqrt(sum/num.size());
}

// решение неявной схемы через метод прогонки (TDMA)
void implicit_euler_step(vector<double>& u, double c, double dt, double dx) {
    size_t n = u.size();
    vector<double> a(n-1, -c*dt/dx);  // поддиагональ
    vector<double> b(n, 1.0);         // диагональ
    vector<double> d(u);              // правая часть

    // TDMA прогонка (простейший вариант для периодики не используется)
    // Граничные условия Dirichlet: u[0]=u[n-1]=0
    for(size_t i=1;i<n-1;i++) {
        b[i] += c*dt/dx;
    }

    // прямой ход TDMA
    vector<double> c_prime(n-1,0.0), d_prime(n,0.0);
    c_prime[1] = 0.0;
    d_prime[1] = d[1]/b[1];
    for(size_t i=2;i<n-1;i++) {
        c_prime[i] = 0.0; // подходим для трёхдиагоналки
        d_prime[i] = (d[i] - a[i]*d_prime[i-1])/b[i];
    }
    // обратный ход
    for(int i=n-2;i>=1;i--) {
        u[i] = d_prime[i];
    }
    u[0]=0.0;
    u[n-1]=0.0;
}

int main() {
    int N = 51;
    double L = 1.0;
    double c = 1.0;
    double dt = 0.005;
    int Nt = 100;
    double dx = L/(N-1);

    vector<double> x(N), u_explicit(N), u_implicit(N), u_new(N), u_analytic(N);

    // начальное условие
    for(int i=0;i<N;i++) {
        x[i] = i*dx;
        u_explicit[i] = sin(2*M_PI*x[i]);
        u_implicit[i] = u_explicit[i];
    }

    ofstream fout("solution_hyperbolic.csv");
    fout << "t";
    for(int i=0;i<N;i++) fout << ",x" << i;
    fout << endl;

    // сохраняем начальное состояние
    fout << 0;
    for(int i=0;i<N;i++) fout << "," << u_explicit[i];
    fout << endl;

    // временной цикл
    for(int n=1;n<=Nt;n++) {
        double t = n*dt;

        // --- явный метод ---
        u_new[0]=0.0; u_new[N-1]=0.0;
        for(int i=1;i<N-1;i++)
            u_new[i] = u_explicit[i] - c*dt/dx*(u_explicit[i]-u_explicit[i-1]);
        u_explicit = u_new;

        // --- неявный метод ---
        implicit_euler_step(u_implicit,c,dt,dx);

        // аналитическое решение
        for(int i=0;i<N;i++)
            u_analytic[i] = sin(2*M_PI*(x[i]-c*t));

        // вычисляем ошибки
        double error_explicit = compute_L2(u_explicit,u_analytic);
        double error_implicit = compute_L2(u_implicit,u_analytic);

        cout << "t=" << t 
             << "  L2 explicit=" << error_explicit
             << "  L2 implicit=" << error_implicit << endl;

        // сохраняем данные для графика
        fout << t;
        for(int i=0;i<N;i++) fout << "," << u_explicit[i];
        fout << endl;
    }

    fout.close();
    cout << "Данные сохранены в solution_hyperbolic.csv" << endl;
    return 0;
}
