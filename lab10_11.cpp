#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <mpi.h>
using namespace std;

const double L = 2.0 * M_PI;
const double nu = 0.3;
const double tolerance = 1e-8;

double initial_condition(double x, double nu) {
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

    int nx = 200;
    vector<double> times = {0.03, 0.08, 0.3};

    double parallel_start = MPI_Wtime();

    for (double target_time : times) {
        double dx = L / nx;
        double dt = 0.05 * dx * dx / nu;  // Стабильный шаг по времени
        int nt = static_cast<int>(target_time / dt) + 1;

        // Распределение точек по процессам
        int proc_nx = nx / size;
        int rem = nx % size;
        int start, end;
        
        if (rank < rem) {
            proc_nx++;
            start = rank * proc_nx;
        } else {
            start = rank * proc_nx + rem;
        }
        end = start + proc_nx - 1;

        vector<double> u(proc_nx), u_new(proc_nx);

        // Инициализация
        for (int i = 0; i < proc_nx; i++) {
            double x = (start + i) * dx;
            u[i] = initial_condition(x, nu);
        }

        double computation_start = MPI_Wtime();

        for (int n = 0; n < nt; n++) {
            double left, right;
            int left_proc = (rank - 1 + size) % size;
            int right_proc = (rank + 1) % size;

            // Обмен граничными значениями для периодических условий
            MPI_Sendrecv(&u[0], 1, MPI_DOUBLE, left_proc, 0,
                        &right, 1, MPI_DOUBLE, right_proc, 0, 
                        MPI_COMM_WORLD, &status);
            
            MPI_Sendrecv(&u[proc_nx - 1], 1, MPI_DOUBLE, right_proc, 1,
                        &left, 1, MPI_DOUBLE, left_proc, 1,
                        MPI_COMM_WORLD, &status);

            // Вычисление нового шага
            if (proc_nx > 1) {
                u_new[0] = u[0] - dt/dx * u[0] * (u[0] - left) + 
                           dt/(dx*dx) * nu * (u[1] - 2*u[0] + left);
                
                for (int i = 1; i < proc_nx - 1; i++) {
                    u_new[i] = u[i] - dt/dx * u[i] * (u[i] - u[i-1]) + 
                               dt/(dx*dx) * nu * (u[i+1] - 2*u[i] + u[i-1]);
                }
                
                u_new[proc_nx - 1] = u[proc_nx - 1] - dt/dx * u[proc_nx - 1] * (u[proc_nx - 1] - u[proc_nx - 2]) + 
                                    dt/(dx*dx) * nu * (right - 2*u[proc_nx - 1] + u[proc_nx - 2]);
            } else {
                // Если у процесса всего одна точка
                u_new[0] = u[0] - dt/dx * u[0] * (u[0] - left) + 
                           dt/(dx*dx) * nu * (right - 2*u[0] + left);
            }

            // Проверка сходимости
            double local_max_diff = 0.0;
            for (int i = 0; i < proc_nx; i++) {
                double diff = fabs(u_new[i] - u[i]);
                if (diff > local_max_diff) local_max_diff = diff;
                u[i] = u_new[i];
            }

            double global_max_diff;
            MPI_Allreduce(&local_max_diff, &global_max_diff, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);

            if (global_max_diff < tolerance && n > 0) {
                if (rank == 0) {
                    cout << "Converged at iteration " << n << " for t = " << target_time << endl;
                }
                break;
            }
        }

        // Сбор результатов на процессе 0
        vector<double> local_data(proc_nx * 2);
        for (int i = 0; i < proc_nx; i++) {
            double x = (start + i) * dx;
            local_data[i*2] = x;
            local_data[i*2 + 1] = u[i];
        }

        if (rank == 0) {
            vector<double> all_x, all_u;
            
            // Данные процесса 0
            for (int i = 0; i < proc_nx; i++) {
                all_x.push_back(local_data[i*2]);
                all_u.push_back(local_data[i*2 + 1]);
            }

            // Данные от других процессов
            for (int src = 1; src < size; src++) {
                int src_proc_nx;
                MPI_Recv(&src_proc_nx, 1, MPI_INT, src, 2, MPI_COMM_WORLD, &status);
                
                vector<double> buf(src_proc_nx * 2);
                MPI_Recv(buf.data(), src_proc_nx * 2, MPI_DOUBLE, src, 3, MPI_COMM_WORLD, &status);
                
                for (int j = 0; j < src_proc_nx; j++) {
                    all_x.push_back(buf[j*2]);
                    all_u.push_back(buf[j*2 + 1]);
                }
            }

            // Запись результатов
            string filename = "burgers_solution_t" + to_string(target_time) + ".txt";
            ofstream fout(filename);
            fout << "# x u_numerical u_analytical error" << endl;
            
            double max_error = 0.0;
            for (int i = 0; i < all_x.size(); i++) {
                double ana = analytical_solution(all_x[i], target_time, nu);
                double error = fabs(all_u[i] - ana);
                fout << all_x[i] << " " << all_u[i] << " " << ana << " " << error << endl;
                
                if (error > max_error) max_error = error;
            }
            
            fout.close();
            cout << "Time " << target_time << ": max_error = " << max_error 
                
        } else {
            MPI_Send(&proc_nx, 1, MPI_INT, 0, 2, MPI_COMM_WORLD);
            MPI_Send(local_data.data(), proc_nx * 2, MPI_DOUBLE, 0, 3, MPI_COMM_WORLD);
        }
        
        MPI_Barrier(MPI_COMM_WORLD);
    }

    double parallel_end = MPI_Wtime();    
    if (rank == 0) {
        cout << "Total parallel time: " << parallel_end - parallel_start << " seconds" << endl;
        cout << "Total analytical time: " << analytical_end - analytical_start << " seconds" << endl;
    }

    MPI_Finalize();
    return 0;
}