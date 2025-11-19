#include <mpi.h>
#include <iostream>
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int data = rank;
    int recv_data;

    if (rank == 1 || rank == 2) {
        int other = (rank == 1 ? 2 : 1);
        MPI_Sendrecv(&data, 1, MPI_INT, other, 0,
                     &recv_data, 1, MPI_INT, other, 0,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        cout << "rank " << rank << " gets " << recv_data << endl;
    }

    MPI_Finalize();
    return 0;
}
