#include <mpi.h>
#include <iostream>
#include <cstring> // для строк
using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double start, end;

    if (size < 5) {
        if (rank == 0)
            cout << "5 processes kerek\n";
        MPI_Finalize();
        return 0;
    }


    int data_int = 123;
    int recv_int;

    float data_float = 12.34f;
    float recv_float;

    double data_double = 56.789;
    double recv_double;

    char data_char = 'Z';
    char recv_char;

    char data_str[20] = "MPI_TEST";
    char recv_str[20];

    if (rank == 0) {
        //int 
        MPI_Send(&data_int, 1, MPI_INT, 1, 0, MPI_COMM_WORLD);
        MPI_Ssend(&data_int, 1, MPI_INT, 2, 0, MPI_COMM_WORLD);

        int bufsize = MPI_BSEND_OVERHEAD + sizeof(int);
        char* buffer = new char[bufsize];
        MPI_Buffer_attach(buffer, bufsize);
        MPI_Bsend(&data_int, 1, MPI_INT, 3, 0, MPI_COMM_WORLD);
        MPI_Buffer_detach(&buffer, &bufsize);
        delete[] buffer;

        MPI_Rsend(&data_int, 1, MPI_INT, 4, 0, MPI_COMM_WORLD);

        /*
        //  FLOAT 
        MPI_Send(&data_float, 1, MPI_FLOAT, 1, 0, MPI_COMM_WORLD);
        MPI_Ssend(&data_float, 1, MPI_FLOAT, 2, 0, MPI_COMM_WORLD);
        int bufsize = MPI_BSEND_OVERHEAD + sizeof(float);
        char* buffer = new char[bufsize];
        MPI_Buffer_attach(buffer, bufsize);
        MPI_Bsend(&data_float, 1, MPI_FLOAT, 3, 0, MPI_COMM_WORLD);
        MPI_Buffer_detach(&buffer, &bufsize);
        delete[] buffer;
        MPI_Rsend(&data_float, 1, MPI_FLOAT, 4, 0, MPI_COMM_WORLD);
        */

        /*
        //   DOUBLE
        MPI_Send(&data_double, 1, MPI_DOUBLE, 1, 0, MPI_COMM_WORLD);
        MPI_Ssend(&data_double, 1, MPI_DOUBLE, 2, 0, MPI_COMM_WORLD);
        int bufsize = MPI_BSEND_OVERHEAD + sizeof(double);
        char* buffer = new char[bufsize];
        MPI_Buffer_attach(buffer, bufsize);
        MPI_Bsend(&data_double, 1, MPI_DOUBLE, 3, 0, MPI_COMM_WORLD);
        MPI_Buffer_detach(&buffer, &bufsize);
        delete[] buffer;
        MPI_Rsend(&data_double, 1, MPI_DOUBLE, 4, 0, MPI_COMM_WORLD);
        */

        /*
        // CHAR
        MPI_Send(&data_char, 1, MPI_CHAR, 1, 0, MPI_COMM_WORLD);
        MPI_Ssend(&data_char, 1, MPI_CHAR, 2, 0, MPI_COMM_WORLD);
        int bufsize = MPI_BSEND_OVERHEAD + sizeof(char);
        char* buffer = new char[bufsize];
        MPI_Buffer_attach(buffer, bufsize);
        MPI_Bsend(&data_char, 1, MPI_CHAR, 3, 0, MPI_COMM_WORLD);
        MPI_Buffer_detach(&buffer, &bufsize);
        delete[] buffer;
        MPI_Rsend(&data_char, 1, MPI_CHAR, 4, 0, MPI_COMM_WORLD);
        */

        /*
        // STRING
        MPI_Send(data_str, 20, MPI_CHAR, 1, 0, MPI_COMM_WORLD);
        MPI_Ssend(data_str, 20, MPI_CHAR, 2, 0, MPI_COMM_WORLD);
        int bufsize = MPI_BSEND_OVERHEAD + 20;
        char* buffer = new char[bufsize];
        MPI_Buffer_attach(buffer, bufsize);
        MPI_Bsend(data_str, 20, MPI_CHAR, 3, 0, MPI_COMM_WORLD);
        MPI_Buffer_detach(&buffer, &bufsize);
        delete[] buffer;
        MPI_Rsend(data_str, 20, MPI_CHAR, 4, 0, MPI_COMM_WORLD);
        */
        
        
        for (int i = 1; i <= 4; i++) {
            int ok;
            MPI_Recv(&ok, 1, MPI_INT, i, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            cout << "Rank0 fets confirmation from " << i << endl;
        }
    }

    if (rank >= 1 && rank <= 4) {
        start = MPI_Wtime();

        // RECVIVE
        MPI_Recv(&recv_int, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        //MPI_Recv(&recv_float, 1, MPI_FLOAT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        //MPI_Recv(&recv_double, 1, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        //MPI_Recv(&recv_char, 1, MPI_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        //MPI_Recv(recv_str, 20, MPI_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
      

        end = MPI_Wtime();

        cout << "rank " << rank << " gets ";

        cout << recv_int;          
        //cout << recv_float;      
        //cout << recv_double;    
        //cout << recv_char;      
        //cout << recv_str;        

        cout << " spends: " << end - start << " s\n";

        int ok = 1;
        MPI_Send(&ok, 1, MPI_INT, 0, 1, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
