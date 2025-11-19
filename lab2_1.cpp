#include <iostream>
using namespace std;

int main() {
    int n, m, p, t;
    cout << "Количество строк в 1 матрице:";
    cin >> n;
    cout << "Количество cтолбцов в 1 матрице:";
    cin >> m;
    cout << "Количество строк во 2 матрице:";
    cin >> p;
    cout << "Количество столбцов во 2 матрице:";
    cin >> t;
    
    if (m!=p) {
       cout<<"Чтобы выполнить умножение m и p должны быть равны!";
       return 0;
    }

    int A[n][m], B[p][t], C[n][t];

    for (int i = 0; i < n; i++)
        for (int j = 0; j < t; j++)
            C[i][j] = 0;


    cout << "Элементы первой матрицы (" << n << "x" << m << "):"<<endl;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++)
            cin >> A[i][j];

    cout << "Элементы второй матрицы (" << p << "x" << t << "):" << endl;
    for (int i = 0; i < p; i++)
        for (int j = 0; j < t; j++)
            cin >> B[i][j];

    
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < t; j++) {
            for (int k = 0; k < m; k++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < t; j++) {
            cout << C[i][j] << " ";
        }
        cout << endl;
    }

    return 0;
}
