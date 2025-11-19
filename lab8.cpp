#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include "mpi.h"

using namespace std;

double my_func(double x) {
    return 2.0 * exp(x) * cos(x);
}

double analytical_solution(double x) {
    return -exp(x) * sin(x) + (exp(1) * sin(1) - 1) * x + 1;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Status status;

    int nx, iter;
    double tol = 1e-6;

    if (rank == 0) {
        cin >> nx >> iter;
    }
    MPI_Bcast(&nx, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&iter, 1, MPI_INT, 0, MPI_COMM_WORLD);

    double dx = 1.0 / (nx-1);

    int proc_nx = nx / size;
    int rem = nx % size;
    int start, end;

    if (rank == size - 1) {
        proc_nx += rem;
        start = rank * (nx / size);
        end = start + proc_nx - 1;
    } else {
        start = rank * proc_nx;
        end = start + proc_nx - 1;
    }

    vector<double> p(proc_nx, 0.0);
    vector<double> p_new(proc_nx, 0.0);

    for (int i = 0; i < proc_nx; ++i) {
        double x = (start + i) * dx;
        p[i] = 1.0 - x;
    }

    if (rank == 0) {
        p[0] = 1.0;
    }
    if (rank == size - 1) {
        p[proc_nx - 1] = 0.0;
    }

    double start_time = MPI_Wtime();

    for (int n = 0; n < iter; n++) {
        double left, right;

        

        double local_max = 0.0;

        for (int i = 0; i < proc_nx; i++) {
            double x = (start + i) * dx;
            double left_p, right_p;

            if (i == 0) {
                if (rank == 0)
                    left_p = 1.0;
                else
                    left_p = left;
            } else {
                left_p = p[i - 1];
            }

            if (i == proc_nx - 1) {
                if (rank == size - 1)
                    right_p = 0.0;
                else
                    right_p = right;
            } else {
                right_p = p[i + 1];
            }

            p_new[i] = 0.5 * (left_p + right_p + dx * dx * my_func(x));

            double diff = fabs(p_new[i] - p[i]);
            if (diff > local_max)
                local_max = diff;
        }
        
        if (rank < size - 1) {
            MPI_Send(&p[proc_nx - 1], 1, MPI_DOUBLE, rank + 1, 0, MPI_COMM_WORLD);
            MPI_Recv(&right, 1, MPI_DOUBLE, rank + 1, 1, MPI_COMM_WORLD, &status);
        }
        if (rank > 0) {
            MPI_Send(&p[0], 1, MPI_DOUBLE, rank - 1, 1, MPI_COMM_WORLD);
            MPI_Recv(&left, 1, MPI_DOUBLE, rank - 1, 0, MPI_COMM_WORLD, &status);
        }
        
        for (int i = 0; i < proc_nx; i++) {
            p[i] = p_new[i];
        }

        double global_max = 0.0;
        if (rank > 0) {
            MPI_Send(&local_max, 1, MPI_DOUBLE, 0, 2, MPI_COMM_WORLD);
        }
        if (rank == 0) {
            global_max = local_max;
            for (int i = 1; i < size; i++) {
                double recv_diff;
                MPI_Recv(&recv_diff, 1, MPI_DOUBLE, i, 2, MPI_COMM_WORLD, &status);
                if (recv_diff > global_max)
                    global_max = recv_diff;
            }
        }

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
        proc_data[i*2 + 1] = p[i];
    }

    if (rank == 0) {
        ofstream outfile("sol.txt");
        outfile << "# x u_numerical u_analytical" << endl;

        vector<double> all_x, all_p;

        for (int i = 0; i < proc_nx; i++) {
            all_x.push_back(proc_data[i*2]);
            all_p.push_back(proc_data[i*2 + 1]);
        }
for (int i = 1; i < size; i++) {
            int other_nx;
            MPI_Recv(&other_nx, 1, MPI_INT, i, 4, MPI_COMM_WORLD, &status);
            vector<double> buf(other_nx * 2);
            MPI_Recv(buf.data(), other_nx * 2, MPI_DOUBLE, i, 5, MPI_COMM_WORLD, &status);
            for (int j = 0; j < other_nx; j++) {
                all_x.push_back(buf[j * 2]);
                all_p.push_back(buf[j * 2 + 1]);
            }
        }

        all_p[0] = 1.0;
        all_p[all_p.size()-1] = 0.0;

        for (int i = 0; i < all_x.size(); i++) {
            double analytical = analytical_solution(all_x[i]);
            outfile << all_x[i] << " " << all_p[i] << " " << analytical << endl;
        }
        outfile.close();
    } else {
        MPI_Send(&proc_nx, 1, MPI_INT, 0, 4, MPI_COMM_WORLD);
        MPI_Send(proc_data.data(), proc_nx * 2, MPI_DOUBLE, 0, 5, MPI_COMM_WORLD);
    }

    double proc_err = 0.0, proc_max_err = 0.0;
    for (int i = 0; i < proc_nx; i++) {
        double x = (start + i) * dx;
        double err = fabs(p[i] - analytical_solution(x));
        proc_err += err * err;
        if (err > proc_max_err)
            proc_max_err = err;
    }

    if (rank == 0) {
        double total_err = proc_err;
        double max_err = proc_max_err;
        for (int i = 1; i < size; i++) {
            double e, me;
            MPI_Recv(&e, 1, MPI_DOUBLE, i, 6, MPI_COMM_WORLD, &status);
            MPI_Recv(&me, 1, MPI_DOUBLE, i, 7, MPI_COMM_WORLD, &status);
            total_err += e;
            if (me > max_err)
                max_err = me;
        }
        cout << "Max error: " << max_err << endl;
        cout << "Time: " << total_time << endl;
    } else {
        MPI_Send(&proc_err, 1, MPI_DOUBLE, 0, 6, MPI_COMM_WORLD);
        MPI_Send(&proc_max_err, 1, MPI_DOUBLE, 0, 7, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}