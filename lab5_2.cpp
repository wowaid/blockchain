#include <mpi.h>
#include <iostream>
#include <vector>
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Status st;

    if (rank == 0) {
        // процесс 0 отправляет массивы разной длины
        int a1[3] = {1, 2, 3};
        int a2[5] = {4, 5, 6, 7, 8};
        int a3[7] = {9, 10, 11, 12, 13, 14, 15};

        MPI_Send(a1, 3, MPI_INT, 1, 0, MPI_COMM_WORLD);
        MPI_Send(a2, 5, MPI_INT, 2, 0, MPI_COMM_WORLD);
        MPI_Send(a3, 7, MPI_INT, 3, 0, MPI_COMM_WORLD);

        int sum;
        for (int i = 1; i <= 3; i++) {
            MPI_Recv(&sum, 1, MPI_INT, i, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            cout << "local sum " << i << " = " << sum << endl;
        }
    } else {
        // процессы 1,2,3 не знают размер заранее
        MPI_Probe(0, 0, MPI_COMM_WORLD, &st);
        int count;
        MPI_Get_count(&st, MPI_INT, &count);

        vector<int> arr(count);
        MPI_Recv(arr.data(), count, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        int s = 0;
        for (int x : arr) s += x;
        cout << "rank " << rank << " gets " << count << " elem, sum  = " << s << endl;

        MPI_Send(&s, 1, MPI_INT, 0, 1, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
