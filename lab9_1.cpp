#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <mpi.h>
using namespace std;

int main(int argc, char** argv){
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double x0 = 0.0, xL = 3.0;
    int M = 600;
    double dx = (xL - x0) / M;
    double nu = 4.0;
    double dt = 0.5 * dx*dx / (2.0*nu);
    double tmax = 0.3;

    int Npoints = M + 1;
    vector<int> counts(size), displs(size);
    int base = Npoints / size;
    int rem = Npoints % size;
    for (int r = 0; r < size; r++)
        counts[r] = base + (r < rem ? 1 : 0);
    displs[0] = 0;
    for (int r = 1; r < size; r++)
        displs[r] = displs[r-1] + counts[r-1];

    int local_n = counts[rank];
    int gstart = displs[rank];
    int gend = gstart + local_n - 1;

    vector<double> u(local_n + 2), u_new(local_n + 2);
    auto global_x = [&](int gi){ return x0 + gi * dx; };
    auto u0 = [&](double x){ return 9.0*x - x*x*x; };

    for (int local_i = 1; local_i <= local_n; ++local_i){
        int gi = gstart + (local_i - 1);
        u[local_i] = u0(global_x(gi));
    }
    if (gstart == 0) u[1] = 0.0;
    if (gend == M) u[local_n] = 0.0;

    double t = 0.0;
    vector<double> output_times = {0.03, 0.08, 0.3};
    size_t next_out = 0;

    MPI_Barrier(MPI_COMM_WORLD);
    double tstart = MPI_Wtime();
    int step = 0;

    while (t < tmax - 1e-12) {
        if (t + dt > tmax) dt = tmax - t;

        int left = (rank == 0) ? MPI_PROC_NULL : rank - 1;
        int right = (rank == size - 1) ? MPI_PROC_NULL : rank + 1;

        // --- Взаимный обмен данными без Sendrecv ---
        if (rank % 2 == 0) {
            // Четные сначала шлют, потом принимают
            if (right != MPI_PROC_NULL)
                MPI_Send(&u[local_n], 1, MPI_DOUBLE, right, 0, MPI_COMM_WORLD);
            if (left != MPI_PROC_NULL)
                MPI_Send(&u[1], 1, MPI_DOUBLE, left, 1, MPI_COMM_WORLD);

            if (left != MPI_PROC_NULL)
                MPI_Recv(&u[0], 1, MPI_DOUBLE, left, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            else
                u[0] = 0.0;

            if (right != MPI_PROC_NULL)
                MPI_Recv(&u[local_n + 1], 1, MPI_DOUBLE, right, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            else
                u[local_n + 1] = 0.0;
        } else {
            // Нечетные сначала принимают, потом шлют
            if (left != MPI_PROC_NULL)
                MPI_Recv(&u[0], 1, MPI_DOUBLE, left, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            else
                u[0] = 0.0;

            if (right != MPI_PROC_NULL)
                MPI_Recv(&u[local_n + 1], 1, MPI_DOUBLE, right, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            else
                u[local_n + 1] = 0.0;

            if (right != MPI_PROC_NULL)
                MPI_Send(&u[local_n], 1, MPI_DOUBLE, right, 0, MPI_COMM_WORLD);
            if (left != MPI_PROC_NULL)
                MPI_Send(&u[1], 1, MPI_DOUBLE, left, 1, MPI_COMM_WORLD);
        }

        double coef = dt * nu / (dx*dx);

        for (int local_i = 1; local_i <= local_n; ++local_i) {
            int gi = gstart + (local_i - 1);
            if (gi == 0 || gi == M)
                u_new[local_i] = 0.0;
            else
                u_new[local_i] = u[local_i] + coef * (u[local_i+1] - 2.0*u[local_i] + u[local_i-1]);
        }

        u.swap(u_new);
        t += dt;
        step++;

        if (next_out < output_times.size() && t + 1e-12 >= output_times[next_out]) {
            vector<int> gcounts(size), gdispls(size);
            for (int r = 0; r < size; r++) gcounts[r] = counts[r];
            gdispls[0] = 0;
            for (int r = 1; r < size; r++) gdispls[r] = gdispls[r-1] + gcounts[r-1];

            vector<double> local_buf(local_n);
            for (int i = 0; i < local_n; i++) local_buf[i] = u[i + 1];

            vector<double> global_buf;
            if (rank == 0) global_buf.resize(Npoints);

            MPI_Gatherv(local_buf.data(), local_n, MPI_DOUBLE,
                        rank == 0 ? global_buf.data() : nullptr,
                        gcounts.data(), gdispls.data(), MPI_DOUBLE,
                        0, MPI_COMM_WORLD);

            if (rank == 0) {
                char fname[256];
                sprintf(fname, "num_mpi_t%.3f.dat", output_times[next_out]);
                ofstream fout(fname);
                fout << "# x u\n";
                for (int gi = 0; gi < Npoints; ++gi)
                    fout << global_x(gi) << " " << global_buf[gi] << "\n";
                fout.close();
                cout << "Rank 0 wrote " << fname << " at t=" << t << "\n";
            }
            next_out++;
        }
    }

    double tend = MPI_Wtime();
    double elapsed = tend - tstart;

    // --- Замена MPI_Reduce: ручная передача времени ---
    double max_elapsed = elapsed;
    if (rank == 0) {
        for (int r = 1; r < size; ++r) {
            double recv_time;
            MPI_Recv(&recv_time, 1, MPI_DOUBLE, r, 99, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            if (recv_time > max_elapsed)
                max_elapsed = recv_time;
        }
        cout << "MPI solver finished in " << max_elapsed
             << " s (max over ranks), steps = " << step << "\n";
        ofstream tf("time_mpi.txt");
        tf << max_elapsed << "\n";
        tf.close();
    } else {
        MPI_Send(&elapsed, 1, MPI_DOUBLE, 0, 99, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
