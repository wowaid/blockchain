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
        double bk = (2.0 / (k * M_PI)) * (cos(k * M_PI * b / L) - cos(k * M_PI * a / L));
        double term = bk * sin(k * M_PI * x / L) * exp(-nu * pow(k * M_PI / L, 2) * t);
        sum += term;
    }
    return 1.0 + sum;
}

double initial_condition(double x) {
    if (x >= 0.5 && x <= 1.0) return 2.0;
    return 1.0;
}

void parallel_solution_for_time(double target_time, vector<double>& u_result, int rank, int size) {
    int Nt = static_cast<int>(target_time / dt);
    int Nlocal = (Nx - 2) / size;
    int remainder = (Nx - 2) % size;

    int start_i, end_i;
    if (rank < remainder) {
        start_i = rank * (Nlocal + 1) + 1;
        end_i = start_i + Nlocal + 1;
    } else {
        start_i = rank * Nlocal + remainder + 1;
        end_i = start_i + Nlocal;
    }

    vector<double> local_u_old(end_i - start_i + 2);
    vector<double> local_u_new(end_i - start_i + 2);

    // начальные значения
    for (int i = 0; i < local_u_old.size(); i++) {
        int global_i = start_i + i - 1;
        double x = global_i * dx;
        local_u_old[i] = initial_condition(x);
    }

    double max_diff = 0.0;
    int iter = 0;

    do {
        iter++;
        MPI_Request reqs[4];
        int req_count = 0;

        if (rank > 0) {
            MPI_Isend(&local_u_old[1], 1, MPI_DOUBLE, rank - 1, 0, MPI_COMM_WORLD, &reqs[req_count++]);
            MPI_Irecv(&local_u_old[0], 1, MPI_DOUBLE, rank - 1, 0, MPI_COMM_WORLD, &reqs[req_count++]);
        }
        if (rank < size - 1) {
            MPI_Isend(&local_u_old[local_u_old.size() - 2], 1, MPI_DOUBLE, rank + 1, 0, MPI_COMM_WORLD, &reqs[req_count++]);
            MPI_Irecv(&local_u_old[local_u_old.size() - 1], 1, MPI_DOUBLE, rank + 1, 0, MPI_COMM_WORLD, &reqs[req_count++]);
        }
        MPI_Waitall(req_count, reqs, MPI_STATUSES_IGNORE);

        // граничные условия
        if (rank == 0) local_u_old[0] = 1.0;
        if (rank == size - 1) local_u_old[local_u_old.size() - 1] = 1.0;

        // шаг по времени
        max_diff = 0.0;
        for (int i = 1; i < local_u_old.size() - 1; i++) {
            local_u_new[i] = local_u_old[i] + (nu * dt / (dx * dx)) *
                            (local_u_old[i + 1] - 2 * local_u_old[i] + local_u_old[i - 1]);
            max_diff = max(max_diff, fabs(local_u_new[i] - local_u_old[i]));
        }

        swap(local_u_old, local_u_new);

        if (rank != 0) {
            MPI_Send(&max_diff, 1, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD);
        } else {
            double global_max = max_diff;
            double temp;
            for (int src = 1; src < size; src++) {
                MPI_Recv(&temp, 1, MPI_DOUBLE, src, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                global_max = max(global_max, temp);
            }
            for (int dst = 1; dst < size; dst++) {
                MPI_Send(&global_max, 1, MPI_DOUBLE, dst, 2, MPI_COMM_WORLD);
            }
            max_diff = global_max;
        }
        if (rank != 0) {
            MPI_Recv(&max_diff, 1, MPI_DOUBLE, 0, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

    } while (max_diff > tolerance && iter < Nt);

    if (rank == 0) u_result.resize(Nx, 1.0);
    vector<double> local_internal(local_u_old.size() - 2);
    for (int i = 0; i < local_internal.size(); i++)
        local_internal[i] = local_u_old[i + 1];

    if (rank == 0) {
        u_result[0] = 1.0;
        u_result[Nx - 1] = 1.0;
        int offset = 1;
        for (int src = 0; src < size; src++) {
            int proc_points = (src < remainder) ? Nlocal + 1 : Nlocal;
            if (src == 0) {
                for (int i = 0; i < proc_points; i++)
                    u_result[offset + i] = local_internal[i];
            } else {
                vector<double> recv(proc_points);
                MPI_Recv(recv.data(), proc_points, MPI_DOUBLE, src, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                for (int i = 0; i < proc_points; i++)
                    u_result[offset + i] = recv[i];
            }
            offset += proc_points;
        }
    } else {
        MPI_Send(local_internal.data(), local_internal.size(), MPI_DOUBLE, 0, 3, MPI_COMM_WORLD);
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    vector<double> times = {0.03, 0.08, 0.3};

    if (rank == 0) cout << "diffusion solver\n";

    for (double t : times) {
        vector<double> u;
        parallel_solution_for_time(t, u, rank, size);

        if (rank == 0) {
            ofstream fout("solution_t_" + to_string(t) + ".txt");
            ofstream ferr("error_t_" + to_string(t) + ".txt");
            for (int i = 0; i < Nx; i++) {
                double x = i * dx;
                double ana = analytical_solution(x, t);
                double err = fabs(u[i] - ana);
                fout << x << " " << u[i] << " " << ana << "\n";
                ferr << x << " " << err << "\n";
            }
            fout.close();
            ferr.close();
            cout << "Saved results for t = " << t << " s\n";
        }
    }

    MPI_Finalize();
    return 0;
}