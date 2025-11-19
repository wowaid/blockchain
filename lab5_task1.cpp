#include <mpi.h>
#include <iostream>
#include <vector>
#include <cstring>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 5) {
        if (rank == 0) std::cerr << "This program requires at least 5 processes (0..4).\n";
        MPI_Finalize();
        return 1;
    }

    const int TAG_DATA = 100;
    const int TAG_READY = 200;
    const int TAG_ACK = 300;

    // Data to send
    const int N = 100000; // можно уменьшить для быстрых тестов
    std::vector<int> data(N);
    if (rank == 0) {
        for (int i = 0; i < N; ++i) data[i] = i;
    }

    if (rank >= 1 && rank <= 4) {
        // Рецепиенты: постим Irecv заранее (требуется для Rsend)
        std::vector<int> recvbuf(N, -1);
        MPI_Request req;
        MPI_Irecv(recvbuf.data(), N, MPI_INT, 0, TAG_DATA, MPI_COMM_WORLD, &req);

        // Сообщаем процессу 0, что готовы принять (короткое сообщение)
        int ready = 1;
        MPI_Send(&ready, 1, MPI_INT, 0, TAG_READY + rank, MPI_COMM_WORLD);

        double t_start = MPI_Wtime();
        MPI_Wait(&req, MPI_STATUS_IGNORE);
        double t_end = MPI_Wtime();
        double elapsed = t_end - t_start;

        // Простая проверка полученных данных
        long long sum = 0;
        for (int i = 0; i < N; ++i) sum += recvbuf[i];

        // Отправляем подтверждение процессу 0
        MPI_Send(&elapsed, 1, MPI_DOUBLE, 0, TAG_ACK + rank, MPI_COMM_WORLD);
        MPI_Send(&sum, 1, MPI_LONG_LONG, 0, TAG_ACK + rank + 10, MPI_COMM_WORLD);

        // Вывод (локально)
        std::cout << "Rank " << rank << " received " << N << " ints; time = "
                  << elapsed << " sec; sum=" << sum << std::endl;
    }

    if (rank == 0) {
        // Ждём readiness от 1..4
        for (int dest = 1; dest <= 4; ++dest) {
            int ready;
            MPI_Recv(&ready, 1, MPI_INT, dest, TAG_READY + dest, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            std::cout << "Got READY from " << dest << std::endl;
        }

        // Подготовим буфер для Bsend
        int bsize = N * sizeof(int) + MPI_BSEND_OVERHEAD;
        std::vector<char> bbuf(bsize);
        MPI_Buffer_attach(bbuf.data(), bsize);

        // 1) MPI_Send to rank 1
        MPI_Send(data.data(), N, MPI_INT, 1, TAG_DATA, MPI_COMM_WORLD);
        std::cout << "Sent via MPI_Send to 1\n";

        // 2) MPI_Ssend to rank 2 (synchronous)
        MPI_Ssend(data.data(), N, MPI_INT, 2, TAG_DATA, MPI_COMM_WORLD);
        std::cout << "Sent via MPI_Ssend to 2\n";

        // 3) MPI_Bsend to rank 3 (buffered)
        MPI_Bsend(data.data(), N, MPI_INT, 3, TAG_DATA, MPI_COMM_WORLD);
        std::cout << "Sent via MPI_Bsend to 3\n";

        // 4) MPI_Rsend to rank 4 (ready send) - безопасно потому что Irecv уже был posted
        MPI_Rsend(data.data(), N, MPI_INT, 4, TAG_DATA, MPI_COMM_WORLD);
        std::cout << "Sent via MPI_Rsend to 4\n";

        // Отсоединяем буфер
        MPI_Buffer_detach(bbuf.data(), &bsize);

        // Ждём подтверждения (elapsed and sum) от 1..4
        for (int src = 1; src <= 4; ++src) {
            double elapsed;
            long long sum;
            MPI_Recv(&elapsed, 1, MPI_DOUBLE, src, TAG_ACK + src, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Recv(&sum, 1, MPI_LONG_LONG, src, TAG_ACK + src + 10, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            std::cout << "Ack from " << src << ": time=" << elapsed << " sec, sum=" << sum << std::endl;
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    MPI_Finalize();
    return 0;
}
