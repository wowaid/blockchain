#include <mpi.h>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    const int N = 11; // число элементов
    vector<int> data;

    if (rank == 0) {
        data.resize(N);
        srand(time(0));
        for (int i = 0; i < N; i++) data[i] = rand() % 100;

        cout << "Array: ";
        for (int x : data) cout << x << " ";
        cout << "\n" << endl;

        int sum_without = 0;
        for (int x : data) sum_without += x;
        cout << "sum without MPI = " << sum_without << endl << endl;

   
        int base = N / size;
        int rem = N % size;

        int offset = 0;
        for (int p = 1; p < size; p++) {
            int count = base + (p < rem ? 1 : 0);
            MPI_Send(&count, 1, MPI_INT, p, 0, MPI_COMM_WORLD);
            MPI_Send(&data[offset], count, MPI_INT, p, 1, MPI_COMM_WORLD);
            offset += count;
        }

  
        int mycount = base + (0 < rem ? 1 : 0);
        vector<int> local(data.begin(), data.begin() + mycount);

        int local_sum = 0;
        for (int x : local) local_sum += x;

        cout << "Rank " << rank << " local data: ";
        for (int x : local) cout << x << " ";
        cout << "| sum = " << local_sum << endl;

    
        int global_sum = local_sum;
        for (int p = 1; p < size; p++) {
            int part_sum;
            MPI_Recv(&part_sum, 1, MPI_INT, p, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            global_sum += part_sum;
        }

        cout << "\nSum by MPI (send/recv) = " << global_sum << endl;
    } 
    else {
        // получаем данные от 0
        int mycount;
        MPI_Recv(&mycount, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        vector<int> local(mycount);
        MPI_Recv(local.data(), mycount, MPI_INT, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        int local_sum = 0;
        for (int x : local) local_sum += x;

        cout << "Rank " << rank << " local data: ";
        for (int x : local) cout << x << " ";
        cout << "| sum = " << local_sum << endl;

        MPI_Send(&local_sum, 1, MPI_INT, 0, 2, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
