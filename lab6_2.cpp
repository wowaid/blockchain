#include <mpi.h>
#include <stdio.h>
#include <math.h>

// Подынтегральная функция
double f(double x, double y) {
    return x / (x*x + y*y);
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Границы интеграла по x
    double a = 1.0, b = 2.0;
    int N = 1000;  // шагов по x
    int M = 1000;  // шагов по y
    double hx = (b - a) / N;

    // Делим диапазон по x между процессами
    int n_local = N / size;
    int start = rank * n_local;
    int end = (rank == size - 1) ? N : start + n_local;

    double local_sum = 0.0;

    // Метод трапеций по x и y
    for (int i = start; i < end; i++) {
        double x1 = a + i * hx;
        double x2 = x1 + hx;
        double xm = 0.5 * (x1 + x2); // середина по x

        double y1_start = x1 / 2.0;
        double y1_end = x1;
        double y2_start = x2 / 2.0;
        double y2_end = x2;

        int m_local = M;
        double hy1 = (y1_end - y1_start) / m_local;
        double hy2 = (y2_end - y2_start) / m_local;

        double inner1 = 0.0, inner2 = 0.0;

        // интеграл по y на нижней границе x1
        for (int j = 0; j <= m_local; j++) {
            double y = y1_start + j * hy1;
            double coef = (j == 0 || j == m_local) ? 0.5 : 1.0;
            inner1 += coef * f(x1, y);
        }
        inner1 *= hy1;

        // интеграл по y на верхней границе x2
        for (int j = 0; j <= m_local; j++) {
            double y = y2_start + j * hy2;
            double coef = (j == 0 || j == m_local) ? 0.5 : 1.0;
            inner2 += coef * f(x2, y);
        }
        inner2 *= hy2;

        // трапеция по x
        local_sum += 0.5 * hx * (inner1 + inner2);
    }

    // Сбор результатов на корневом процессе
    double total_sum = 0.0;
    if (rank == 0) {
        total_sum = local_sum;
        double part;
        for (int src = 1; src < size; src++) {
            MPI_Recv(&part, 1, MPI_DOUBLE, src, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            total_sum += part;
        }
        printf("Интеграл методом трапеций = %.6f\n", total_sum);
    } else {
        MPI_Send(&local_sum, 1, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
