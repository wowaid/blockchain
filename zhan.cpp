#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include "mpi.h"
using namespace std;

double u0(double x, double nu) {
    double a = exp(-x * x/(4 * nu));
    double b = exp(-pow((x - 2 * M_PI), 2)/(4 * nu));
    double f = a + b;
    double der = (-2 * x/(4 * nu)) * a + (4 * M_PI - 2 * x)/(4 * nu) * b;
    
    return -2 * nu/f * der + 4;
}

double analytical_solution(double x, double t, double nu) {
    double a = exp(-pow((x - 4 * t), 2)/(4 * nu * (t + 1)));
    double b = exp(-pow((x - 4*t - 2*M_PI), 2)/(4 * nu * (t + 1)));
    double f = a + b;
    double der = (8*t - 2*x)/(4*nu * (t + 1))* a + (-2*x + 8*t + 4*M_PI)/(4*nu * (t + 1)) * b;
    
    return -2 * nu/f * der + 4;
}


int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Status status;

    int nx;
    double T;
    double nu = 0.3;
    double tol = 1e-8;

    if (rank == 0) {
        cin >> nx >> T;
    }
    MPI_Bcast(&nx, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&T, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    double L = 2.0 * M_PI;
    double dx = L / nx;
    double dt = 0.05 * dx * dx / nu;
    int nt = (T / dt) + 1;

    int proc_nx = nx / size;
    int rem = nx % size;
    int start, end;
    
    if (rank == size - 1) {
        proc_nx = proc_nx + rem;
        start = rank * (nx / size);
        end = start + proc_nx - 1;
    } else {
        start = rank * proc_nx;
        end = start + proc_nx - 1;
    }

    vector<double> u(proc_nx);
    vector<double> u_new(proc_nx);

    for (int i = 0; i < proc_nx; i++) {
        double x = (start + i) * dx;
        u[i] = u0(x, nu);
    }

    double start_time = MPI_Wtime();

    for (int n = 0; n < nt; n++) {
        double left, right;
        int a = (rank - 1 + size) % size;
        int b = (rank + 1) % size;
        double t_max = 0.0;

        MPI_Sendrecv(&u[proc_nx - 1], 1, MPI_DOUBLE, b, 1, &left, 1, MPI_DOUBLE, a, 1, MPI_COMM_WORLD, &status);
        MPI_Sendrecv(&u[0], 1, MPI_DOUBLE, a, 0, &right, 1, MPI_DOUBLE, b, 0, MPI_COMM_WORLD, &status);
        
        u_new[0] = u[0] - dt/dx * u[0] * (u[0] - left) + dt/(dx*dx) * nu * (u[1] - 2 * u[0] + left);

        for (int i = 1; i < proc_nx - 1; i++) {
            u_new[i] = u[i] - dt/dx * u[i] * (u[i] - u[i-1]) + dt/(dx*dx) * nu * (u[i+1] - 2*u[i] + u[i-1]);
        }

        u_new[proc_nx - 1] = u[proc_nx - 1] - dt/dx * u[proc_nx - 1] * (u[proc_nx - 1] - u[proc_nx - 2]) + dt/(dx*dx) * nu * (right - 2 * u[proc_nx - 1] + u[proc_nx - 2]);

        for (int i = 0; i < proc_nx; i++) {
            double t = fabs(u_new[i] - u[i]);
            if (t > t_max){
                t_max = t;
            }
            u[i] = u_new[i];
        }

        double global_max = 0.0;
        MPI_Reduce(&t_max, &global_max, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

        MPI_Bcast(&global_max, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

        if (global_max < tol) {
            break;
        }
    }

    double end_time = MPI_Wtime();
    double total_time = end_time - start_time;

    vector<double> proc_data(proc_nx * 2);
    for (int i = 0; i < proc_nx; i++) {
        double x = (start + i) * dx;
        proc_data[i*2] = x;
        proc_data[i*2 + 1] = u[i];
    }

    if (rank == 0) {
        ofstream outfile("lab10.txt");
        outfile << "# x u_numerical u_analytical" << endl;

        vector<double> all_x, all_u;

        for (int i = 0; i < proc_nx; i++) {
            all_x.push_back(proc_data[i*2]);
            all_u.push_back(proc_data[i*2 + 1]);
        }

        for (int i = 1; i < size; i++) {
            int other_nx;
            MPI_Recv(&other_nx, 1, MPI_INT, i, 4, MPI_COMM_WORLD, &status);
            vector<double> buf(other_nx * 2);
            MPI_Recv(buf.data(), other_nx * 2, MPI_DOUBLE, i, 5, MPI_COMM_WORLD, &status);
            for (int j = 0; j < other_nx; j++) {
                all_x.push_back(buf[j * 2]);
                all_u.push_back(buf[j * 2 + 1]);
            }
        }
        for (int i = 0; i < all_x.size(); i++) {
            double analytical = analytical_solution(all_x[i], T, nu);
            outfile << all_x[i] << " " << all_u[i] << " " << analytical << endl;
        }
        outfile.close();
    } else {
        MPI_Send(&proc_nx, 1, MPI_INT, 0, 4, MPI_COMM_WORLD);
        MPI_Send(proc_data.data(), proc_nx * 2, MPI_DOUBLE, 0, 5, MPI_COMM_WORLD);
    }

    double proc_err = 0.0, proc_max_err = 0.0;
    for (int i = 0; i < proc_nx; i++) {
        double x = (start + i) * dx;
        double err = fabs(u[i] - analytical_solution(x, T, nu));
        proc_err += err * err;
        if (err > proc_max_err)
            proc_max_err = err;
    }

    double total_err = 0.0, max_err = 0.0;
    MPI_Reduce(&proc_err, &total_err, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    MPI_Reduce(&proc_max_err, &max_err, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        cout << "Max error: " << max_err << endl;
        cout << "Time: " << total_time << endl;
    }

    MPI_Finalize();
    return 0;
}