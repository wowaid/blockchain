// ring.c
// Передача сообщений по кольцу. Каждый процесс добавляет свой ранг к числу и передает дальше.
// Запуск: mpirun -np P ./ring
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) fprintf(stderr, "Запустите с числом процессов >= 2\n");
        MPI_Finalize();
        return 1;
    }

    int tag = 0;
    int prev = (rank - 1 + size) % size;
    int next = (rank + 1) % size;
    long value;

    // Инициализация: пусть процесс 0 запускает значение 0 и отправляет дальше.
    if (rank == 0) {
        value = 0L;
        // отправляем первому в кольце (rank 1)
        MPI_Send(&value, 1, MPI_LONG, next, tag, MPI_COMM_WORLD);
        // затем ожидаем получить итог после полного обхода (от prev)
        MPI_Recv(&value, 1, MPI_LONG, prev, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("Процесс %d (root) получил финальное значение = %ld (ожидалось сумма рангов = %d)\n",
               rank, value, (size*(size-1))/2 );
    } else {
        // Остальные процессы: получить, добавить свой ранг, отправить дальше
        MPI_Recv(&value, 1, MPI_LONG, prev, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        value += rank; // добавляем значение ранга
        MPI_Send(&value, 1, MPI_LONG, next, tag, MPI_COMM_WORLD);
        // Каждый процесс может также напечатать, что он сделал
        printf("Процесс %d принял, добавил %d, отправил дальше. Текущее значение = %ld\n",
               rank, rank, value);
    }

    MPI_Finalize();
    return 0;
}
