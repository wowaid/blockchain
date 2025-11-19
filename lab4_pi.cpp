#include <mpi.h>
#include <iostream>
using namespace std;

// частичная сумма ряда Лейбница для pi
double compute_pi_part(int start, int end) {
    double sum = 0.0;
    for (int k = start; k < end; k++) {
        if (k % 2 == 0)
            sum += 1.0 / (2 * k + 1);
        else
            sum -= 1.0 / (2 * k + 1);
    }
    return 4.0 * sum;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int N;
    if (rank == 0) {
        cin >> N;
        // рассылаем N остальным
        for (int p = 1; p < size; p++) {
            MPI_Send(&N, 1, MPI_INT, p, 0, MPI_COMM_WORLD);
        }
    } else {
        MPI_Recv(&N, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    // разбиваем работу
    int chunk = N / size;
    int start = rank * chunk;
    int end   = (rank == size - 1) ? N : start + chunk;

    double local_pi = compute_pi_part(start, end);

    if (rank == 0) {
        double global_pi = local_pi;
        // собираем суммы от всех
        for (int p = 1; p < size; p++) {
            double part_sum;
            MPI_Recv(&part_sum, 1, MPI_DOUBLE, p, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            global_pi += part_sum;
        }
        cout << "pi ≈ " << global_pi << endl;
    } else {
        // отправляем свою сумму на 0
        MPI_Send(&local_pi, 1, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
