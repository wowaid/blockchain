#include <mpi.h>
#include <iostream>
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int data = 123; // одно число для отправки
    int recv_data;
    double start, end;

    if (size < 5) {
        if (rank == 0)
            cout << "5 proccess kerek\n";
        MPI_Finalize();
        return 0;
    }

    if (rank == 0) {
        // процесс 0 отправляет одинаковые данные
        MPI_Send(&data, 1, MPI_INT, 1, 0, MPI_COMM_WORLD);
        MPI_Ssend(&data, 1, MPI_INT, 2, 0, MPI_COMM_WORLD);

        // для Bsend нужен буфер
        int bufsize = MPI_BSEND_OVERHEAD + sizeof(int);
        char* buffer = new char[bufsize];
        MPI_Buffer_attach(buffer, bufsize);
        MPI_Bsend(&data, 1, MPI_INT, 3, 0, MPI_COMM_WORLD);
        MPI_Buffer_detach(&buffer, &bufsize);
        delete[] buffer;

        // Rsend получатель уже ждёт
        MPI_Rsend(&data, 1, MPI_INT, 4, 0, MPI_COMM_WORLD);

        // ждем подтверждения
        for (int i = 1; i <= 4; i++) {
            int ok;
            MPI_Recv(&ok, 1, MPI_INT, i, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            cout << "Rank 0 gets confirmation from " << i << endl;
        }
    }

    if (rank >= 1 && rank <= 4) {
        start = MPI_Wtime();
        MPI_Recv(&recv_data, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        end = MPI_Wtime();

        cout << "rank " << rank << " recieves " << recv_data
             << " time spent " << end - start << " s\n";

        int ok = 1;
        MPI_Send(&ok, 1, MPI_INT, 0, 1, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
