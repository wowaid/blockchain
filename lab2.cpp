#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>

using namespace std;

int main() {
    srand(time(0)); 

    int rowsA, colsA, rowsB, colsB;

    cout << "Введите кол-во строк 1ой матрицы: ";
    cin >> rowsA;
    cout << "Введите кол-во столбцов 1ой матрицы: ";
    cin >> colsA;

    cout << "Введите кол-во строк 2ой матрицы: ";
    cin >> rowsB;
    cout << "Введите кол-во столбцов 2ой матрицы: ";
    cin >> colsB;

    if (colsA != rowsB) {
        cout << "Матрицы нельзя перемножить" << endl;
        return 1;
    }

    // создаем матрицы
    vector<vector<int>> A(rowsA, vector<int>(colsA));
    vector<vector<int>> B(rowsB, vector<int>(colsB));
    vector<vector<int>> C(rowsA, vector<int>(colsB, 0));

    // заполняем A и B случайными числами от [1..99]
    for (int i = 0; i < rowsA; i++) {
        for (int j = 0; j < colsA; j++) {
            A[i][j] = rand() % 99 + 1;
        }
    }

    for (int i = 0; i < rowsB; i++) {
        for (int j = 0; j < colsB; j++) {
            B[i][j] = rand() % 99 + 1;
        }
    }

    // умножение: C = A * B
    for (int i = 0; i < rowsA; i++) {
        for (int j = 0; j < colsB; j++) {
            for (int k = 0; k < colsA; k++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }

    // показываем A
    cout << "\nМатрица A:" << endl;
    for (int i = 0; i < rowsA; i++) {
        for (int j = 0; j < colsA; j++) {
            cout << A[i][j] << "\t";
        }
        cout << endl;
    }

    // показываем B
    cout << "\nМатрица B:" << endl;
    for (int i = 0; i < rowsB; i++) {
        for (int j = 0; j < colsB; j++) {
            cout << B[i][j] << "\t";
        }
        cout << endl;
    }

    //  C конечный
    cout << "\nРезультат (A * B):" << endl;
    for (int i = 0; i < rowsA; i++) {
        for (int j = 0; j < colsB; j++) {
            cout << C[i][j] << "\t";
        }
        cout << endl;
    }

    return 0;
}
