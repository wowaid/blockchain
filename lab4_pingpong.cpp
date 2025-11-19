#include <mpi.h>
#include <iostream>
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 2) {
        if (rank == 0) cerr << "Ping-pong needs only 2 processes.\n";
        MPI_Finalize();
        return 1;
    }

    int N; // число обменов
    if (rank == 0) {
        cin >> N;
        MPI_Send(&N, 1, MPI_INT, 1, 0, MPI_COMM_WORLD);
    } else {
        MPI_Recv(&N, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    int partner = 1 - rank;
    int tag = 0;
    int message = 0;

    // синхронизируем старт
    if (rank == 0) {
        MPI_Send(&message, 1, MPI_INT, partner, 99, MPI_COMM_WORLD);
        MPI_Recv(&message, 1, MPI_INT, partner, 99, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    } else {
        MPI_Recv(&message, 1, MPI_INT, partner, 99, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Send(&message, 1, MPI_INT, partner, 99, MPI_COMM_WORLD);
    }

    double t0 = MPI_Wtime();

    if (rank == 0) {
        for (int i = 0; i < N; ++i) {
            MPI_Send(&i, 1, MPI_INT, partner, tag, MPI_COMM_WORLD);
            MPI_Recv(&message, 1, MPI_INT, partner, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    } else {
        for (int i = 0; i < N; ++i) {
            MPI_Recv(&message, 1, MPI_INT, partner, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Send(&message, 1, MPI_INT, partner, tag, MPI_COMM_WORLD);
        }
    }

    double t1 = MPI_Wtime();

    if (rank == 0) {
        double total_time = t1 - t0;
        double avg_roundtrip = total_time / N;
        cout << "Ping-pong exchanges: " << N
             << ", total time = " << total_time << " s"
             << ", avg round-trip time = " << avg_roundtrip << " s\n";
    }

    MPI_Finalize();
    return 0;
}
