#include <mpi.h>
#include <iostream>
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    int data = rank;
    int recv_data;

    if (rank == 1) {
        MPI_Ssend(&data, 1, MPI_INT, 2, 0, MPI_COMM_WORLD);
        MPI_Recv(&recv_data, 1, MPI_INT, 2, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        cout << "Rank 1 gets " << recv_data << endl;
    }
    if (rank == 2) {
        MPI_Ssend(&data, 1, MPI_INT, 1, 0, MPI_COMM_WORLD);
        MPI_Recv(&recv_data, 1, MPI_INT, 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        cout << "Rank 2 gets " << recv_data << endl;
    }

    MPI_Finalize();
    return 0;
}
