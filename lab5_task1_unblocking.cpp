// task1_mixed_sends_lecture.cpp
// Используем только "лекционные" функции: MPI_Isend, MPI_Issend, MPI_Ibsend, MPI_Irsend, MPI_Irecv, MPI_Wait, MPI_Waitall, MPI_Wtime, MPI_Buffer_attach/detach, MPI_Barrier
#include <mpi.h>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 5) {
        if (rank == 0) std::cerr << "Нужно как минимум 5 процессов (0..4)\n";
        MPI_Finalize();
        return 1;
    }

    const int TAG_DATA = 10;
    const int TAG_ACK  = 20;
    const int N = 200000; // размер сообщений (можно менять для тестов)

    if (rank == 0) {
        // Подготовим данные
        std::vector<int> data(N);
        for (int i = 0; i < N; ++i) data[i] = i;

        // Для Ibsend нужно прикрепить буфер
        int bsize = N * sizeof(int) + MPI_BSEND_OVERHEAD;
        std::vector<char> bbuf(bsize);
        MPI_Buffer_attach(bbuf.data(), bsize);

        // Используем неблокирующие варианты, чтобы соответствовать "лекционному" списку.
        MPI_Request reqs[4];
        // Процесс 1: имитируем MPI_Send (заменим на MPI_Isend + Wait)
        MPI_Isend(data.data(), N, MPI_INT, 1, TAG_DATA, MPI_COMM_WORLD, &reqs[0]);
        // Процесс 2: имитируем MPI_Ssend -> используем MPI_Issend (синхронный неблокирующий)
        MPI_Issend(data.data(), N, MPI_INT, 2, TAG_DATA, MPI_COMM_WORLD, &reqs[1]);
        // Процесс 3: имитируем MPI_Bsend -> используем MPI_Ibsend (буферизированный неблокирующий)
        MPI_Ibsend(data.data(), N, MPI_INT, 3, TAG_DATA, MPI_COMM_WORLD, &reqs[2]);
        // Процесс 4: имитируем MPI_Rsend -> используем MPI_Irsend (ready неблокирующий)
        // Важно: на принимающей стороне Irecv должен быть постен прежде, чем вызов Irsend даст корректность;
        // в нашем коде принимающие процессы постят Irecv до барьера ниже.
        MPI_Irsend(data.data(), N, MPI_INT, 4, TAG_DATA, MPI_COMM_WORLD, &reqs[3]);

        // Ждём завершения всех отправок
        MPI_Waitall(4, reqs, MPI_STATUSES_IGNORE);

        // Открепляем буфер
        MPI_Buffer_detach(bbuf.data(), &bsize);

        // Получаем подтверждения от 1..4 — получаем время и контрольную сумму (long long)
        for (int src = 1; src <= 4; ++src) {
            double recv_time;
            long long sum;
            MPI_Recv(&recv_time, 1, MPI_DOUBLE, src, TAG_ACK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Recv(&sum, 1, MPI_LONG_LONG, src, TAG_ACK + 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            std::cout << "Ack from " << src << ": recv_time=" << recv_time << "s, sum=" << sum << "\n";
        }
    } else if (rank >= 1 && rank <= 4) {
        // Постим Irecv заранее — это важно для корректности Irsend (ready send)
        std::vector<int> recvbuf(N, -1);
        MPI_Request rreq;
        MPI_Irecv(recvbuf.data(), N, MPI_INT, 0, TAG_DATA, MPI_COMM_WORLD, &rreq);

        // Barrier чтобы гарантировать, что все Irecv поставлены до отправки Irsend
        MPI_Barrier(MPI_COMM_WORLD);

        // Засекаем время: от точки готовности принять до завершения Irecv
        double t0 = MPI_Wtime();
        MPI_Wait(&rreq, MPI_STATUS_IGNORE);
        double t1 = MPI_Wtime();

        // Простая проверка: сумма элементов
        long long sum = 0;
        for (int i = 0; i < N; ++i) sum += recvbuf[i];

        double recv_time = t1 - t0;
        // Отправляем подтверждение процессу 0
        MPI_Send(&recv_time, 1, MPI_DOUBLE, 0, TAG_ACK, MPI_COMM_WORLD);
        MPI_Send(&sum, 1, MPI_LONG_LONG, 0, TAG_ACK + 1, MPI_COMM_WORLD);

        // Локальный вывод
        std::cout << "Rank " << rank << " received " << N << " ints; time=" << recv_time << "s; sum=" << sum << "\n";
    }

    MPI_Finalize();
    return 0;
}
