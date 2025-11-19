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

    int rows, cols;
    rows = 0;
    cols = 0;

    // ---- Ввод размеров матрицы только на процессе 0 ----
    if (rank == 0) {
        cout << "Введите количество строк и столбцов матрицы: ";
        cin >> rows >> cols;

        // Рассылаем размеры всем процессам
        for (int i = 1; i < size; i++) {
            MPI_Send(&rows, 1, MPI_INT, i, 0, MPI_COMM_WORLD);
            MPI_Send(&cols, 1, MPI_INT, i, 0, MPI_COMM_WORLD);
        }
    } 
    else {
        MPI_Recv(&rows, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
        MPI_Recv(&cols, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
    }

    // ---- Векторы и матрица ----
    vector<vector<int>> A;
    vector<int> B(cols);
    vector<int> result(rows, 0);
    vector<double> process_time(size, 0); // время выполнения каждого процесса

    // ---- Распределение строк ----
    int base = rows / size;
    int extra = rows % size;
    int start, end;

    if (rank < extra) {
        start = rank * (base + 1);
        end = start + (base + 1);
    } else {
        start = rank * base + extra;
        end = start + base;
    }

    int my_rows = end - start;

    // ---- Генерация данных ----
    if (rank == 0) {
        A.resize(rows, vector<int>(cols));
        cout << "\nМатрица A:" << endl;
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                A[i][j] = rand() % 10;
                cout << A[i][j] << " ";
            }
            cout << endl;
        }

        cout << "\nВектор B:" << endl;
        for (int i = 0; i < cols; i++) {
            B[i] = rand() % 10;
            cout << B[i] << " ";
        }
        cout << endl;

        // ---- Рассылаем строки матрицы другим процессам ----
        for (int i = 1; i < size; i++) {
            int s, e;
            if (i < extra) {
                s = i * (base + 1);
                e = s + (base + 1);
            } else {
                s = i * base + extra;
                e = s + base;
            }
            for (int k = s; k < e; k++) {
                MPI_Send(A[k].data(), cols, MPI_INT, i, 0, MPI_COMM_WORLD);
            }
        }

        // ---- Рассылаем вектор всем ----
        for (int i = 1; i < size; i++) {
            MPI_Send(B.data(), cols, MPI_INT, i, 1, MPI_COMM_WORLD);
        }

        // ---- Процесс 0 вычисляет свою часть ----
        double t1 = MPI_Wtime();
        for (int i = start; i < end; i++) {
            int sum = 0;
            for (int j = 0; j < cols; j++)
                sum += A[i][j] * B[j];
            result[i] = sum;
        }
        double t2 = MPI_Wtime();
        process_time[0] = t2 - t1;
    }

    // ---- Остальные процессы ----
    else {
        vector<int> recvB(cols);
        MPI_Recv(recvB.data(), cols, MPI_INT, 0, 1, MPI_COMM_WORLD, &status);

        double start_t = MPI_Wtime();
        for (int i = 0; i < my_rows; i++) {
            vector<int> row(cols);
            MPI_Recv(row.data(), cols, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
            
            int sum = 0;
            for (int j = 0; j < cols; j++)
                sum += row[j] * recvB[j];

            MPI_Send(&sum, 1, MPI_INT, 0, 1, MPI_COMM_WORLD);
        }
        double end_t = MPI_Wtime();
        double total = end_t - start_t;

        // отправляем одно время за процесс
        MPI_Send(&total, 1, MPI_DOUBLE, 0, 2, MPI_COMM_WORLD);
    }

    // ---- Сбор результатов на процессе 0 ----
    if (rank == 0) {
        for (int i = 1; i < size; i++) {
            int rows_i = (i < extra) ? base + 1 : base;
            int start_i = (i < extra) ? i * (base + 1) : i * base + extra;

            for (int k = 0; k < rows_i; k++) {
                int value;
                MPI_Recv(&value, 1, MPI_INT, i, 1, MPI_COMM_WORLD, &status);
                result[start_i + k] = value;
            }

            double proc_t;
            MPI_Recv(&proc_t, 1, MPI_DOUBLE, i, 2, MPI_COMM_WORLD, &status);
            process_time[i] = proc_t;
        }

        // ---- Вывод результата ----
        cout << "\nРезультат (A * B):" << endl;
        for (int i = 0; i < rows; i++)
            cout << result[i] << " ";
        cout << endl;

        cout << "\nВремя выполнения процессов:" << endl;
        for (int i = 0; i < size; i++)
            cout << "Процесс " << i << ": " << process_time[i] * 1000 << " мс" << endl;
    }

    MPI_Finalize();
    return 0;
}
