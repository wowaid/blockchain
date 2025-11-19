#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <mpi.h>

using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double nu = 0.3;      
    double L = 2 * M_PI;  
    double T = 0.03;       
    int N = 100;         
    int steps = 1000;     

    double dx = L / (N - 1);
    double dt = T / steps;

    vector<double> x(N);
    vector<double> u(N);
    vector<double> u_new(N);
    vector<double> u_anal(N);

    for (int i = 0; i < N; i++) {
        x[i] = i * dx;
    }

    // Начальные условия (простая реализация)
    for (int i = 0; i < N; i++) {
        double phi = exp(-x[i]*x[i]/(4*nu)) + exp(-(x[i]-2*M_PI)*(x[i]-2*M_PI)/(4*nu));
        double dphi = (-x[i]/(2*nu))*exp(-x[i]*x[i]/(4*nu)) + (-(x[i]-2*M_PI)/(2*nu))*exp(-(x[i]-2*M_PI)*(x[i]-2*M_PI)/(4*nu));
        u[i] = -2*nu/phi * dphi + 4;
    }

    int local_N = N / size;
    int remainder = N % size;
    if (rank < remainder) local_N++;

    int start = 0;
    for (int i = 0; i < rank; i++) {
        if (i < remainder) start += N/size + 1;
        else start += N/size;
    }

    vector<double> u_local(local_N);
    for (int i = 0; i < local_N; i++) {
        u_local[i] = u[start + i];
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double start_t = MPI_Wtime();

    for (int n = 0; n < steps; n++) {
        double left_ghost, right_ghost;

        if (size > 1) {
            // обмен граничными значениями
            int left = (rank == 0) ? size - 1 : rank - 1;
            int right = (rank == size - 1) ? 0 : rank + 1;

            MPI_Sendrecv(&u_local[0], 1, MPI_DOUBLE, left, 0,
                         &left_ghost, 1, MPI_DOUBLE, left, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

            MPI_Sendrecv(&u_local[local_N - 1], 1, MPI_DOUBLE, right, 0,
                         &right_ghost, 1, MPI_DOUBLE, right, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        } else {
            left_ghost = u_local[local_N - 1];
            right_ghost = u_local[0];
        }

        vector<double> temp = u_local;
        for (int i = 0; i < local_N; i++) {
            double u_left, u_right;

            if (i == 0) u_left = left_ghost;
            else u_left = u_local[i - 1];

            if (i == local_N - 1) u_right = right_ghost;
            else u_right = u_local[i + 1];

            double conv = u_local[i] * (dt/dx) * (u_local[i] - u_left);
            double diff = nu * (dt/(dx*dx)) * (u_right - 2*u_local[i] + u_left);

            temp[i] = u_local[i] - conv + diff;
        }
        u_local = temp;
    }

    double end_t = MPI_Wtime();
    double time_par = end_t - start_t;

    vector<int> counts(size);
    vector<int> displs(size);
    int disp = 0;
    for (int i = 0; i < size; i++) {
        counts[i] = (i < remainder) ? (N/size + 1) : (N/size);
        displs[i] = disp;
        disp += counts[i];
    }

    MPI_Gatherv(u_local.data(), local_N, MPI_DOUBLE,
                u.data(), counts.data(), displs.data(), MPI_DOUBLE, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        
        double start_anal = MPI_Wtime();
        for (int i = 0; i < N; i++) {
            double phi = exp(-(x[i]-4*T)*(x[i]-4*T)/(4*nu*(T+1))) + exp(-(x[i]-4*T-2*M_PI)*(x[i]-4*T-2*M_PI)/(4*nu*(T+1)));
            double dphi = (-(x[i]-4*T)/(2*nu*(T+1)))*exp(-(x[i]-4*T)*(x[i]-4*T)/(4*nu*(T+1))) +
                          (-(x[i]-4*T-2*M_PI)/(2*nu*(T+1)))*exp(-(x[i]-4*T-2*M_PI)*(x[i]-4*T-2*M_PI)/(4*nu*(T+1)));
            u_anal[i] = -2*nu/phi * dphi + 4;
        }
        double end_anal = MPI_Wtime();
        double time_ana = end_anal - start_anal;

        cout << "Parallel time: " << time_par << " s" << endl;
        cout << "Sequential time: " << time_ana<< " s"<< endl;

        double max_error = 0.0; 
        for (int i = 0; i < N; i++) {
            double diff = fabs(u[i] - u_anal[i]);
            if (diff > max_error) max_error = diff;
        }    

        ofstream f("burgers_2.txt");
        for (int i = 0; i < N; i++) {
            f << x[i] << "\t" << u[i] << "\t" << u_anal[i] << "\t" << fabs(u[i]-u_anal[i]) << endl;
        }
        f.close();
    }

    MPI_Finalize();
    return 0;
}