#include <iostream>
using namespace std;

// вычисляем число e через ряд 1 + 1/1! + 1/2! + ...
double compute_e(int N) {
    double sum = 1.0;
    double term = 1.0;
    for (int k = 1; k <= N; k++) {
        term = term / k;  
        sum = sum + term;
    }
    return sum;
}

// вычисляем число pi через ряд Лейбница: pi = 4*(1 - 1/3 + 1/5 - 1/7 + ...)
double compute_pi(int N) {
    double sum = 0.0;
    for (int k = 0; k < N; k++) {
        if (k % 2 == 0) 
            sum += 1.0 / (2 * k + 1);
        else sum -= 1.0 / (2 * k + 1);
    }
    return 4.0 * sum;
}

int main() {
    int N;

    cout << "steps for e: ";
    cin >> N;
    cout << "e = " << compute_e(N) << endl;

    cout << "steps for pi: ";
    cin >> N;
    cout << "pi = " << compute_pi(N) << endl;

    return 0;
}