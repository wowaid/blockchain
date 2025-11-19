#include <mpi.h>
#include <stdio.h>
#include <math.h>

double f(double x, double y) {
    return x / (x*x + y*y);
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

 
    double a = 1.0, b = 2.0;
    int N = 1000;  
    int M = 1000;  
    double hx = (b - a) / N;


    int n_local = N / size;
    int start = rank * n_local;
    int end = (rank == size - 1) ? N : start + n_local;

    
    double t_start = MPI_Wtime();

    double local_sum = 0.0;

    
    for (int i = start; i < end; i++) {
        double x1 = a + i * hx;
        double x2 = x1 + hx;

        double y1_start = x1 / 2.0;
        double y1_end = x1;
        double y2_start = x2 / 2.0;
        double y2_end = x2;

        double hy1 = (y1_end - y1_start) / M;
        double hy2 = (y2_end - y2_start) / M;

        double inner1 = 0.0, inner2 = 0.0;

        // интеграл по y на нижней границе x1
        for (int j = 0; j <= M; j++) {
            double y = y1_start + j * hy1;
            double coef = (j == 0 || j == M) ? 0.5 : 1.0;
            inner1 += coef * f(x1, y);
        }
        inner1 *= hy1;

        // интеграл по y на верхней границе x2
        for (int j = 0; j <= M; j++) {
            double y = y2_start + j * hy2;
            double coef = (j == 0 || j == M) ? 0.5 : 1.0;
            inner2 += coef * f(x2, y);
        }
        inner2 *= hy2;

        // трапеция по x
        local_sum += 0.5 * hx * (inner1 + inner2);
    }

    double t_end = MPI_Wtime();
    double local_time = t_end - t_start;

    
    printf("Процесс %d: локальная сумма = %.8f, время = %.6f сек.\n",
           rank, local_sum, local_time);

    
    if (rank == 0) {
        double total_sum = local_sum;
        double total_time = local_time;

        for (int src = 1; src < size; src++) {
            double part, t_part;
            MPI_Recv(&part, 1, MPI_DOUBLE, src, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Recv(&t_part, 1, MPI_DOUBLE, src, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);


            total_sum += part;
            total_time += t_part;
        }

        printf("\nИтоговый интеграл = %.5f\n", total_sum);
        printf("Суммарное время всех процессов = %.5f сек.\n", total_time);
    } else {
        MPI_Send(&local_sum, 1, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);
        MPI_Send(&local_time, 1, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
