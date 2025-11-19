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

    // Параметры (можно уменьшить для тестирования)
    double nu = 0.3;      
    double L = 2 * M_PI;  
    double T = 0.03;       
    int N = 100;         
    int steps = 1000;     

    double dx = L / N ;
    double dt = 0.05 * dx * dx / nu;

    vector<double> x(N);
    vector<double> u(N);
    vector<double> u_anal(N);

    // Предварительное вычисление координат
    for (int i = 0; i < N; i++) {
        x[i] = i * dx;
    }

    // Начальные условия
    if (rank == 0) {
        for (int i = 0; i < N; i++) {
            double x_val = x[i];
            double exp1 = exp(-x_val*x_val/(4*nu));
            double exp2 = exp(-(x_val-2*M_PI)*(x_val-2*M_PI)/(4*nu));
            double phi = exp1 + exp2;
            double dphi = (-x_val/(2*nu))*exp1 + (-(x_val-2*M_PI)/(2*nu))*exp2;
            u[i] = -2*nu/phi * dphi + 4;
        }
    }

    // Распределение данных
    int local_N = N / size;
    int remainder = N % size;
    if (rank < remainder) local_N++;

    vector<int> counts(size);
    vector<int> displs(size);
    int disp = 0;
    for (int i = 0; i < size; i++) {
        counts[i] = (i < remainder) ? (N/size + 1) : (N/size);
        displs[i] = disp;
        disp += counts[i];
    }

    int start = displs[rank];
    vector<double> u_local(local_N);

    // Рассылка начальных условий
    MPI_Bcast(u.data(), N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    for (int i = 0; i < local_N; i++) {
        u_local[i] = u[start + i];
    }

    // Временной цикл
    MPI_Barrier(MPI_COMM_WORLD);
    double start_t = MPI_Wtime();

    vector<double> temp(local_N);  // Предварительное выделение памяти
    
    for (int n = 0; n < steps; n++) {
        double left_ghost, right_ghost;

        if (size > 1) {
            int left_neighbor = (rank == 0) ? size - 1 : rank - 1;
            int right_neighbor = (rank == size - 1) ? 0 : rank + 1;

            MPI_Sendrecv(&u_local[0], 1, MPI_DOUBLE, left_neighbor, 0,
                         &left_ghost, 1, MPI_DOUBLE, right_neighbor, 0, 
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE);

            MPI_Sendrecv(&u_local[local_N - 1], 1, MPI_DOUBLE, right_neighbor, 1,
                         &right_ghost, 1, MPI_DOUBLE, left_neighbor, 1, 
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        } else {
            left_ghost = u_local[local_N - 1];
            right_ghost = u_local[0];
        }

        // Обновление значений
        for (int i = 0; i < local_N; i++) {
            double u_left = (i == 0) ? left_ghost : u_local[i - 1];
            double u_right = (i == local_N - 1) ? right_ghost : u_local[i + 1];

            double conv = u_local[i] * (dt/dx) * (u_local[i] - u_left);
            double diff = nu * (dt/(dx*dx)) * (u_right - 2*u_local[i] + u_left);

            temp[i] = u_local[i] - conv + diff;
        }
        
        swap(u_local, temp);  // Быстрый обмен вместо копирования
    }

    double end_t = MPI_Wtime();
    double time_par = end_t - start_t;

    // Сбор результатов
    MPI_Gatherv(u_local.data(), local_N, MPI_DOUBLE,
                u.data(), counts.data(), displs.data(), MPI_DOUBLE, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        // Аналитическое решение
        double start_anal = MPI_Wtime();
        for (int i = 0; i < N; i++) {
            double x_val = x[i];
            double arg1 = (x_val-4*T)*(x_val-4*T)/(4*nu*(T+1));
            double arg2 = (x_val-4*T-2*M_PI)*(x_val-4*T-2*M_PI)/(4*nu*(T+1));
            double exp1 = exp(-arg1);
            double exp2 = exp(-arg2);
            double phi = exp1 + exp2;
            double dphi = (-(x_val-4*T)/(2*nu*(T+1)))*exp1 + 
                         (-(x_val-4*T-2*M_PI)/(2*nu*(T+1)))*exp2;
            u_anal[i] = -2*nu/phi * dphi + 4;
        }
        double end_anal = MPI_Wtime();

        double max_error = 0.0; 
        for (int i = 0; i < N; i++) {
            double diff = fabs(u[i] - u_anal[i]);
            if (diff > max_error) max_error = diff;
        }  

        cout << "Parallel time: " << time_par << " s" << endl;
        cout << "Analytical computation time: " << (end_anal - start_anal) << " s" << endl;
        cout<< max_error;


        // Сохранение результатов
        ofstream f("burgers_results.txt");
        f << "x\tnumerical\tanalytical\terror\n";
        for (int i = 0; i < N; i++) {
            double error = fabs(u[i] - u_anal[i]);
            f << x[i] << "\t" << u[i] << "\t" << u_anal[i] << "\t" << error << endl;
        }
        f.close();
        
    }

    MPI_Finalize();
    return 0;
}