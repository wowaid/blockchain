#include <mpi.h>
#include <iostream>
using namespace std;

// частичная сумма ряда для e: 1/k! = 1 + 1/1! + 1/2! + ...
double compute_e_part(int start, int end) {
    double sum = 0.0;
    double fact = 1.0;
    for (int k = 0; k <= end; k++) {
        if (k > 0) fact *= k;
        if (k >= start) sum += 1.0 / fact;
    }
    return sum;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int N;
    if (rank == 0) {
        cin >> N;
        for (int p = 1; p < size; p++) {
            MPI_Send(&N, 1, MPI_INT, p, 0, MPI_COMM_WORLD);
        }
    } else {
        MPI_Recv(&N, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }


    int chunk = N / size;
    int start = rank * chunk;
    int end = (rank == size - 1) ? N : start + chunk;

    double local_e = compute_e_part(start, end);

    if (rank == 0) {
        double global_e = local_e;
        // собираем суммы от всех
        for (int p = 1; p < size; p++) {
            double part_sum;
            MPI_Recv(&part_sum, 1, MPI_DOUBLE, p, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            global_e += part_sum;
        }
        cout << "e ≈ " << global_e << endl;
    } else {
        // отправляем свою сумму на 0
        MPI_Send(&local_e, 1, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
