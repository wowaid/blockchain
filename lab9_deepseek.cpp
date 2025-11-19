#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <mpi.h>

// Параметры задачи
const double L = 2.0;          // Длина области
const double T = 0.3;          // Время моделирования
const double nu = 0.1;         // Коэффициент диффузии

// Параметры сетки
const int Nx = 1000;           // Количество точек по пространству
const int Nt = 3000;           // Количество шагов по времени
const double dx = L / (Nx - 1);
const double dt = T / Nt;

// Аналитическое решение (фундаментальное решение уравнения диффузии)
double analytical_solution(double x, double t, double x0, double sigma) {
    if (t == 0) {
        // Начальное условие
        if (x >= 0.5 && x <= 1.0) return 2.0;
        else return 1.0;
    }
    
    // Для упрощения используем приближенное аналитическое решение
    // В реальной задаче нужно использовать точное фундаментальное решение
    double center = 0.75;  // центр начального распределения
    double width = 0.25;   // ширина начального распределения
    
    // Приближенное решение - сглаженная функция
    double arg = (x - center) / sqrt(4 * nu * t + width * width);
    return 1.0 + exp(-arg * arg);
}

// Функция для записи результатов в файл
void write_to_file(const std::vector<double>& x, const std::vector<double>& u, 
                   const std::vector<double>& u_analytical, const std::string& filename) {
    std::ofstream file(filename);
    file << "x,numerical,analytical,error\n";
    for (size_t i = 0; i < x.size(); ++i) {
        file << x[i] << "," << u[i] << "," << u_analytical[i] << "," 
             << fabs(u[i] - u_analytical[i]) << "\n";
    }
    file.close();
}

// Последовательная версия
void sequential_solver() {
    std::vector<double> u(Nx, 1.0);      // Текущее решение
    std::vector<double> u_new(Nx, 1.0);  // Новое решение
    std::vector<double> x(Nx);           // Координаты
    
    // Инициализация координат
    for (int i = 0; i < Nx; ++i) {
        x[i] = i * dx;
    }
    
    // Начальное условие
    for (int i = 0; i < Nx; ++i) {
        if (x[i] >= 0.5 && x[i] <= 1.0) {
            u[i] = 2.0;
        } else {
            u[i] = 1.0;
        }
    }
    
    double start_time = MPI_Wtime();
    
    // Временной цикл
    for (int n = 0; n < Nt; ++n) {
        double current_time = n * dt;
        
        // Применение явной схемы
        for (int i = 1; i < Nx - 1; ++i) {
            u_new[i] = u[i] + (nu * dt / (dx * dx)) * (u[i+1] - 2*u[i] + u[i-1]);
        }
        
        // Граничные условия (Неймана)
        u_new[0] = u_new[1];
        u_new[Nx-1] = u_new[Nx-2];
        
        std::swap(u, u_new);
        
        // Сохранение результатов для определенных моментов времени
        if (fabs(current_time - 0.03) < dt/2 || 
            fabs(current_time - 0.08) < dt/2 || 
            fabs(current_time - 0.3) < dt/2) {
            
            std::vector<double> u_analytical(Nx);
            for (int i = 0; i < Nx; ++i) {
                u_analytical[i] = analytical_solution(x[i], current_time, 0.75, 0.25);
            }
            
            std::string filename = "sequential_t" + std::to_string(int(current_time*1000)) + "ms.csv";
            write_to_file(x, u, u_analytical, filename);
        }
    }
    
    double end_time = MPI_Wtime();
    std::cout << "Sequential time: " << (end_time - start_time) << " seconds\n";
}

// Параллельная версия с MPI
void parallel_solver(int rank, int size) {
    // Распределение точек по процессам
    int points_per_process = Nx / size;
    int remainder = Nx % size;
    
    int local_Nx = points_per_process + (rank < remainder ? 1 : 0);
    int start_index = rank * points_per_process + std::min(rank, remainder);
    int end_index = start_index + local_Nx - 1;
    
    // Добавляем ghost cells для коммуникации
    std::vector<double> u_local(local_Nx + 2, 1.0);      // +2 для ghost cells
    std::vector<double> u_new_local(local_Nx + 2, 1.0);  // +2 для ghost cells
    std::vector<double> x_local(local_Nx);
    
    // Инициализация локальных координат
    for (int i = 0; i < local_Nx; ++i) {
        int global_index = start_index + i;
        x_local[i] = global_index * dx;
        
        // Начальное условие
        if (x_local[i] >= 0.5 && x_local[i] <= 1.0) {
            u_local[i+1] = 2.0;  // +1 из-за ghost cell слева
        } else {
            u_local[i+1] = 1.0;
        }
    }
    
    double start_time = MPI_Wtime();
    
    // Временной цикл
    for (int n = 0; n < Nt; ++n) {
        double current_time = n * dt;
        
        // Обмен ghost cells между процессами
        MPI_Request requests[4];
        
        // Отправка левой ghost cell и получение правой
        if (rank > 0) {
            MPI_Isend(&u_local[1], 1, MPI_DOUBLE, rank-1, 0, MPI_COMM_WORLD, &requests[0]);
            MPI_Irecv(&u_local[0], 1, MPI_DOUBLE, rank-1, 1, MPI_COMM_WORLD, &requests[1]);
        }
        
        // Отправка правой ghost cell и получение левой
        if (rank < size - 1) {
            MPI_Isend(&u_local[local_Nx], 1, MPI_DOUBLE, rank+1, 1, MPI_COMM_WORLD, &requests[2]);
            MPI_Irecv(&u_local[local_Nx+1], 1, MPI_DOUBLE, rank+1, 0, MPI_COMM_WORLD, &requests[3]);
        }
        
        // Ожидание завершения коммуникации
        if (rank > 0) {
            MPI_Waitall(2, requests, MPI_STATUSES_IGNORE);
        }
        if (rank < size - 1) {
            MPI_Waitall(2, &requests[2], MPI_STATUSES_IGNORE);
        }
        
        // Применение явной схемы
        for (int i = 1; i <= local_Nx; ++i) {
            u_new_local[i] = u_local[i] + (nu * dt / (dx * dx)) * 
                            (u_local[i+1] - 2*u_local[i] + u_local[i-1]);
        }
        
        // Граничные условия для всего домена
        if (rank == 0) {
            u_new_local[1] = u_new_local[2];  // Левая граница
        }
        if (rank == size - 1) {
            u_new_local[local_Nx] = u_new_local[local_Nx-1];  // Правая граница
        }
        
        std::swap(u_local, u_new_local);
        
        // Сбор результатов для визуализации в определенные моменты времени
        if (fabs(current_time - 0.03) < dt/2 || 
            fabs(current_time - 0.08) < dt/2 || 
            fabs(current_time - 0.3) < dt/2) {
            
            // Сбор всех данных в процессе 0
            std::vector<double> u_global;
            std::vector<double> x_global;
            
            if (rank == 0) {
                u_global.resize(Nx);
                x_global.resize(Nx);
            }
            
            // Сбор локальных данных
            std::vector<int> recv_counts(size);
            std::vector<int> displs(size);
            
            for (int i = 0; i < size; ++i) {
                int local_size = points_per_process + (i < remainder ? 1 : 0);
                recv_counts[i] = local_size;
                displs[i] = (i == 0) ? 0 : displs[i-1] + recv_counts[i-1];
            }
            
            // Сбор u (без ghost cells)
            std::vector<double> u_local_no_ghost(local_Nx);
            for (int i = 0; i < local_Nx; ++i) {
                u_local_no_ghost[i] = u_local[i+1];
            }
            
            MPI_Gatherv(u_local_no_ghost.data(), local_Nx, MPI_DOUBLE,
                       u_global.data(), recv_counts.data(), displs.data(), MPI_DOUBLE,
                       0, MPI_COMM_WORLD);
            
            MPI_Gatherv(x_local.data(), local_Nx, MPI_DOUBLE,
                       x_global.data(), recv_counts.data(), displs.data(), MPI_DOUBLE,
                       0, MPI_COMM_WORLD);
            
            // Запись в файл в процессе 0
            if (rank == 0) {
                std::vector<double> u_analytical(Nx);
                for (int i = 0; i < Nx; ++i) {
                    u_analytical[i] = analytical_solution(x_global[i], current_time, 0.75, 0.25);
                }
                
                std::string filename = "parallel_t" + std::to_string(int(current_time*1000)) + "ms.csv";
                write_to_file(x_global, u_global, u_analytical, filename);
            }
        }
    }
    
    double end_time = MPI_Wtime();
    
    if (rank == 0) {
        std::cout << "Parallel time with " << size << " processes: " 
                  << (end_time - start_time) << " seconds\n";
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    if (rank == 0) {
        std::cout << "Solving 1D Diffusion Equation with MPI\n";
        std::cout << "Grid: " << Nx << " points, " << Nt << " time steps\n";
        std::cout << "Parameters: L=" << L << ", T=" << T << ", nu=" << nu << "\n";
    }
    
    // Запуск последовательной версии только в процессе 0
    if (rank == 0 && size == 1) {
        std::cout << "\nRunning sequential version...\n";
        sequential_solver();
    }
    
    MPI_Barrier(MPI_COMM_WORLD);
    
    // Запуск параллельной версии
    if (rank == 0) {
        std::cout << "\nRunning parallel version...\n";
    }
    parallel_solver(rank, size);
    
    MPI_Finalize();
    return 0;
}