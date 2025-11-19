#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
using namespace std;

int main() {
    const int n = 51;
    const double pi = 3.14159265359;
    double dx = 1.0/(n-1);
    double dt = 0.5 * dx*dx; // устойчивый шаг для явной схемы
    double eps = 1e-6;
    int iter = 0;
    double max_diff;

    vector<double> oldP(n), newP(n), analytic(n);

    // начальное условие
    for(int i=0;i<n;i++)
        oldP[i] = sin(pi*i*dx);

    ofstream fout("solution.csv");
    fout << "t";
    for(int i=0;i<n;i++) fout << ",x" << i;
    fout << ",L2_error" << endl;

    double t = 0.0;
    do {
        iter++;
        // граничные условия
        oldP[0] = oldP[n-1] = 0.0;
        newP[0] = newP[n-1] = 0.0;

        max_diff = 0.0;

        // внутренние узлы: явная схема
        for(int i=1;i<n-1;i++) {
            newP[i] = oldP[i] + dt*( (oldP[i+1]-2.0*oldP[i]+oldP[i-1])/(dx*dx) );
            double diff = fabs(newP[i]-oldP[i]);
            if(diff>max_diff) max_diff = diff;
        }

        oldP = newP;
        t += dt;

        // аналитическое решение
        double error_sum = 0.0;
        for(int i=0;i<n;i++){
            analytic[i] = exp(-pi*pi*t)*sin(pi*i*dx);
            error_sum += (newP[i]-analytic[i])*(newP[i]-analytic[i]);
        }
        double L2_error = sqrt(error_sum/n);

        // сохраняем в CSV
        fout << t;
        for(int i=0;i<n;i++) fout << "," << newP[i];
        fout << "," << L2_error << endl;

    } while(max_diff > eps && iter<10000);

    fout.close();
    cout << "Сошлось за " << iter << " итераций" << endl;
    cout << "Данные сохранены в solution.csv" << endl;

    return 0;
}
