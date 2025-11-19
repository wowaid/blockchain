#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include "mpi.h"
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Status status;

    srand(time(0) + rank);

    int rowsA, colsA, rowsB, colsB;

    // Ввод и рассылка размеров 
    if (rank == 0) {
        cin >> rowsA;
        cin >> colsA;
        cin >> rowsB;
        cin >> colsB;

        if (colsA != rowsB) {
            cout << "Ошибка: число столбцов A должно совпадать с числом строк B!\n";
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        for (int j = 1; j < size; j++) {
            MPI_Send(&rowsA, 1, MPI_INT, j, 0, MPI_COMM_WORLD);
            MPI_Send(&colsA, 1, MPI_INT, j, 0, MPI_COMM_WORLD);
            MPI_Send(&rowsB, 1, MPI_INT, j, 0, MPI_COMM_WORLD);
            MPI_Send(&colsB, 1, MPI_INT, j, 0, MPI_COMM_WORLD);
        }
    } else {
        MPI_Recv(&rowsA, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
        MPI_Recv(&colsA, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
        MPI_Recv(&rowsB, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
        MPI_Recv(&colsB, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
    }

    // ---- Матрицы ----
    vector<vector<int>> A(rowsA, vector<int>(colsA));
    vector<vector<int>> B(rowsB, vector<int>(colsB));
    vector<vector<int>> C(rowsA, vector<int>(colsB, 0));

    // ---- Инициализация на rank 0 ----
    if (rank == 0) {
        cout << "\nМатрица A:\n";
        for (int i = 0; i < rowsA; i++) {
            for (int j = 0; j < colsA; j++) {
                A[i][j] = rand() % 10;
                cout << A[i][j] << " ";
            }
            cout << endl;
        }

        cout << "\nМатрица B:\n";
        for (int i = 0; i < rowsB; i++) {
            for (int j = 0; j < colsB; j++) {
                B[i][j] = rand() % 10;
                cout << B[i][j] << " ";
            }
            cout << endl;
        }

        // Рассылка B всем
        for (int j = 1; j < size; j++)
            MPI_Send(B.data()->data(), rowsB * colsB, MPI_INT, j, 1, MPI_COMM_WORLD);
    } else {
        MPI_Recv(B.data()->data(), rowsB * colsB, MPI_INT, 0, 1, MPI_COMM_WORLD, &status);
    }

    // ---- Распределение строк A ----
    int base = rowsA / size;
    int rem = rowsA % size;
    int start, end;
    if (rank < rem) {
        start = rank * (base + 1);
        end = start + (base + 1);
    } else {
        start = rank * base + rem;
        end = start + base;
    }
    int my_rows = end - start;

    // ---- Отправка строк матрицы A ----
    if (rank == 0) {
        for (int p = 1; p < size; p++) {
            int p_start, p_end;
            if (p < rem) {
                p_start = p * (base + 1);
                p_end = p_start + (base + 1);
            } else {
                p_start = p * base + rem;
                p_end = p_start + base;
            }
            int rows_to_send = p_end - p_start;
            for (int i = 0; i < rows_to_send; i++)
                MPI_Send(A[p_start + i].data(), colsA, MPI_INT, p, 2, MPI_COMM_WORLD);
        }
    }

    // ---- Каждому процессу своя часть A ----
    vector<vector<int>> myA(my_rows, vector<int>(colsA));
    if (rank == 0) {
        for (int i = 0; i < my_rows; i++)
            for (int j = 0; j < colsA; j++)
                myA[i][j] = A[start + i][j];
    } else {
        for (int i = 0; i < my_rows; i++)
            MPI_Recv(myA[i].data(), colsA, MPI_INT, 0, 2, MPI_COMM_WORLD, &status);
    }

    // ---- MPI умножение ----
    vector<vector<int>> myC(my_rows, vector<int>(colsB, 0));
    double start_t = MPI_Wtime();

    for (int i = 0; i < my_rows; i++)
        for (int j = 0; j < colsB; j++)
            for (int k = 0; k < colsA; k++)
                myC[i][j] += myA[i][k] * B[k][j];

    double end_t = MPI_Wtime();
    double my_time = end_t - start_t;

    // ---- Отправка результатов ----
    if (rank == 0) {
        for (int i = 0; i < my_rows; i++)
            C[start + i] = myC[i];

        for (int p = 1; p < size; p++) {
            int p_start, p_end;
            if (p < rem) {
                p_start = p * (base + 1);
                p_end = p_start + (base + 1);
            } else {
                p_start = p * base + rem;
                p_end = p_start + base;
            }
            int p_rows = p_end - p_start;
            for (int i = 0; i < p_rows; i++)
                MPI_Recv(C[p_start + i].data(), colsB, MPI_INT, p, 3, MPI_COMM_WORLD, &status);
        }
    } else {
        for (int i = 0; i < my_rows; i++)
            MPI_Send(myC[i].data(), colsB, MPI_INT, 0, 3, MPI_COMM_WORLD);
        MPI_Send(&my_time, 1, MPI_DOUBLE, 0, 4, MPI_COMM_WORLD);
    }

    // ---- Сбор времени и вывод ----
    if (rank == 0) {
        vector<double> times(size);
        times[0] = my_time;
        for (int p = 1; p < size; p++) {
            double t;
            MPI_Recv(&t, 1, MPI_DOUBLE, p, 4, MPI_COMM_WORLD, &status);
            times[p] = t;
        }

        cout << "\nРезультат (A * B = C):\n";
        for (int i = 0; i < rowsA; i++) {
            for (int j = 0; j < colsB; j++)
                cout << C[i][j] << " ";
            cout << endl;
        }

        cout << "\nВремя каждого процесса:\n";
        for (int i = 0; i < size; i++)
            cout << "Процесс " << i << ": " << times[i] << " сек\n";

        // ---- Последовательное решение ----
        vector<vector<int>> seqC(rowsA, vector<int>(colsB, 0));
        clock_t seq_start = clock();
        for (int i = 0; i < rowsA; i++)
            for (int j = 0; j < colsB; j++)
                for (int k = 0; k < colsA; k++)
                    seqC[i][j] += A[i][k] * B[k][j];
        clock_t seq_end = clock();
        double seq_time = double(seq_end - seq_start) / CLOCKS_PER_SEC;

        cout << "\nРезультат без MPI:\n";
        for (int i = 0; i < rowsA; i++) {
            for (int j = 0; j < colsB; j++)
                cout << seqC[i][j] << " ";
            cout << endl;
        }

        cout << "\nВремя последовательного решения: " << seq_time << " сек\n";
    }

    MPI_Finalize();
    return 0;
}
