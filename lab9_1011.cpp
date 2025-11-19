#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <mpi.h>
using namespace std;

const double L = 2.0;
const double nu = 0.3;
const int Nx = 200;
const double dx = L / (Nx - 1);
const double dt = 0.0001;
const double tolerance = 1e-6;

double analytical_solution(double x, double t, int terms = 100) {
    double sum = 0.0;
    double a = 0.5, b = 1.0;
    for (int k = 1; k <= terms; k++) {
        double bk = -(2.0 / (k * M_PI)) * (cos(k * M_PI * b / L) - cos(k * M_PI * a / L));
        double term = bk * sin(k * M_PI * x / L) * exp(-nu * pow(k * M_PI / L, 2) * t);
        sum += term;
    }
    return 1.0 + sum;
}

double initial_condition(double x) {
    if (x >= 0.5 && x <= 1.0) return 2.0;
    return 1.0;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    vector<double> times = {0.03, 0.08, 0.3};

    if (rank == 0) cout << "Diffusion solver\n";

    double tpar_start = MPI_Wtime();

    for (double target_time : times) {
        int internal = Nx - 2;                    
        int Nlocal = (internal) / size;              
        int remainder = (internal) % size;           

        int start_i, end_i;
        if (rank < remainder) {
            start_i = rank * (Nlocal + 1) + 1;
            end_i   = start_i + (Nlocal + 1) - 1;  
        } else {
            start_i = rank * Nlocal + remainder + 1;
            end_i   = start_i + Nlocal - 1;
        }

        int local_internals = (end_i >= start_i) ? (end_i - start_i + 1) : 0;
        int local_size = local_internals + 2;

        vector<double> u_old(local_size, 1.0), u_new(local_size, 1.0);

        for (int li = 0; li < local_size; ++li) {
            int gi = start_i + li - 1; 
            double x;
            if (gi < 0) x = 0.0;
            else if (gi > Nx-1) x = (Nx-1) * dx;
            else x = gi * dx;
            u_old[li] = initial_condition(x);
        }

        int Nt = static_cast<int>(target_time / dt);
        double max_diff = 0.0;
        int iter = 0;

        do {
            ++iter;
            MPI_Request reqs[4];
            int req_count = 0;

            if (rank > 0) {
                MPI_Isend(&u_old[1], 1, MPI_DOUBLE, rank - 1, 10, MPI_COMM_WORLD, &reqs[req_count++]); // отправить свой левый внутренний влево
                MPI_Irecv(&u_old[0],  1, MPI_DOUBLE, rank - 1, 11, MPI_COMM_WORLD, &reqs[req_count++]); // принять в левый ghost
            }
            if (rank < size - 1) {
                MPI_Isend(&u_old[local_size - 2], 1, MPI_DOUBLE, rank + 1, 11, MPI_COMM_WORLD, &reqs[req_count++]); // отправить свой правый внутренний вправо
                MPI_Irecv(&u_old[local_size - 1], 1, MPI_DOUBLE, rank + 1, 10, MPI_COMM_WORLD, &reqs[req_count++]); // принять в правый ghost
            }

            if (req_count > 0) MPI_Waitall(req_count, reqs, MPI_STATUSES_IGNORE);

            if (rank == 0) u_old[0] = 1.0;
            if (rank == size - 1) u_old[local_size - 1] = 1.0;

            max_diff = 0.0;
            for (int i = 1; i < local_size - 1; ++i) {
                u_new[i] = u_old[i] + (nu * dt / (dx * dx)) * (u_old[i+1] - 2.0*u_old[i] + u_old[i-1]);
                double d = fabs(u_new[i] - u_old[i]);
                if (d > max_diff) max_diff = d;
            }

            swap(u_old, u_new);

            if (rank != 0) {
                MPI_Send(&max_diff, 1, MPI_DOUBLE, 0, 20, MPI_COMM_WORLD);
                MPI_Recv(&max_diff, 1, MPI_DOUBLE, 0, 21, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            } else {
                double global_max = max_diff;
                for (int src = 1; src < size; ++src) {
                    double tmp;
                    MPI_Recv(&tmp, 1, MPI_DOUBLE, src, 20, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    if (tmp > global_max) global_max = tmp;
                }
               
                for (int dst = 1; dst < size; ++dst)
                    MPI_Send(&global_max, 1, MPI_DOUBLE, dst, 21, MPI_COMM_WORLD);
                max_diff = global_max;
            }

        } while (max_diff > tolerance && iter < Nt);

        vector<double> local_internal(local_internals);
        for (int i = 0; i < local_internals; ++i) local_internal[i] = u_old[i+1]; 

        if (rank == 0) {
            vector<double> u_total(Nx, 1.0);
            u_total[0] = 1.0; u_total[Nx-1] = 1.0;
            int proc_points0 = (0 < remainder) ? (Nlocal + 1) : Nlocal;
            for (int i = 0; i < proc_points0; ++i) u_total[1 + i] = local_internal[i];

            int offset = 1 + proc_points0;
            for (int src = 1; src < size; ++src) {
                int proc_points = (src < remainder) ? (Nlocal + 1) : Nlocal;
                vector<double> recv(proc_points);
                MPI_Recv(recv.data(), proc_points, MPI_DOUBLE, src, 30, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                for (int i = 0; i < proc_points; ++i) u_total[offset + i] = recv[i];
                offset += proc_points;
            }

            string sname = "solution_t_" + to_string(target_time) + ".txt";
            string ename = "error_t_" + to_string(target_time) + ".txt";
            ofstream fout(sname), ferr(ename);
            for (int i = 0; i < Nx; ++i) {
                double x = i * dx;
                double ana = analytical_solution(x, target_time);
                double err = fabs(u_total[i] - ana);
                fout << x << " " << u_total[i] << " " << ana << "\n";
                ferr << x << " " << err << "\n";
            }
            fout.close(); ferr.close();
            cout << "Saved results for t = " << target_time << " s\n";
        } else {
            MPI_Send(local_internal.data(), local_internal.size(), MPI_DOUBLE, 0, 30, MPI_COMM_WORLD);
        }
        MPI_Barrier(MPI_COMM_WORLD);
    } 

    double tpar_end = MPI_Wtime();
    double parallel_time = tpar_end - tpar_start;

    if (rank == 0) {
        double start_seq = MPI_Wtime();
        int Nt_seq = static_cast<int>(times.back() / dt);
        vector<double> u(Nx,1.0), u_new(Nx,1.0);
        for (int i = 0; i < Nx; ++i) {
            double x = i * dx;
            u[i] = initial_condition(x);
        }
        for (int n = 0; n < Nt_seq; ++n) {
            u[0] = 1.0; u[Nx-1] = 1.0;
            for (int i = 1; i < Nx-1; ++i)
                u_new[i] = u[i] + (nu * dt / (dx*dx)) * (u[i+1] - 2*u[i] + u[i-1]);
            u.swap(u_new);
        }
        double end_seq = MPI_Wtime();
        double sequential_time = end_seq - start_seq;

        cout << "Sequential time: " << sequential_time << " s\n";
        cout << "Parallel time (" << size << " procs): " << parallel_time << " s\n";
        cout << "Speedup = " << sequential_time / parallel_time << "x faster\n\n";
    }

    MPI_Finalize();
    return 0;
}
