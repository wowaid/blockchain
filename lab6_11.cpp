#include <mpi.h>
#include <stdio.h>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);  

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);  
    MPI_Comm_size(MPI_COMM_WORLD, &size);  

    long a;  

    if (rank == 0) {
        a = 0;  
        MPI_Send(&a, 1, MPI_LONG, 1, 0, MPI_COMM_WORLD);  
        MPI_Recv(&a, 1, MPI_LONG, size - 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);  
        printf("Процесс %d получил итоговое число: %ld\n", rank, a);
    }
    else {
        MPI_Recv(&a, 1, MPI_LONG, rank - 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);  
        a = a + rank;  
        if (rank == size - 1) {
            MPI_Send(&a, 1, MPI_LONG, 0, 0, MPI_COMM_WORLD);  
        } else {
            MPI_Send(&a, 1, MPI_LONG, rank + 1, 0, MPI_COMM_WORLD);  
        }
        printf("Процесс %d добавил %d, текущее число = %ld\n", rank, rank, a);
    }

    MPI_Finalize();  
    return 0;
}
