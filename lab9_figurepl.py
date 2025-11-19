import matplotlib.pyplot as plt
import pandas as pd
import os
import numpy as np

# Установим русские шрифты
plt.rcParams['font.family'] = 'DejaVu Sans'
plt.rcParams['font.size'] = 12

def show_comparison():
    print("Визуализация решения уравнения диффузии")
    print("=" * 50)
    
    # Ищем файлы для разных времен
    time_points = [0, 30, 80, 300]  # в миллисекундах
    files_exist = {}
    
    for time_ms in time_points:
        seq_file = f"sequential_t{time_ms}ms.csv"
        par_file = f"parallel_t{time_ms}ms.csv"
        files_exist[time_ms] = {
            'sequential': os.path.exists(seq_file),
            'parallel': os.path.exists(par_file)
        }
    
    if not any(files_exist[time_ms]['sequential'] for time_ms in time_points) and \
       not any(files_exist[time_ms]['parallel'] for time_ms in time_points):
        print("Файлы с результатами не найдены!")
        print("Сначала запустите C++ программу:")
        print("mpicxx -std=c++11 -o diffusion_solver diffusion_solver.cpp")
        print("# Для последовательной версии:")
        print("./diffusion_solver")
        print("# Для параллельной версии:")
        print("mpirun -np 4 ./diffusion_solver")
        return
    
    # Создаем графики для каждого момента времени
    for time_ms in time_points:
        if files_exist[time_ms]['sequential'] or files_exist[time_ms]['parallel']:
            fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(15, 6))
            time_sec = time_ms / 1000.0
            
            if files_exist[time_ms]['sequential'] and files_exist[time_ms]['parallel']:
                # Сравнение последовательной и параллельной версий
                seq_data = pd.read_csv(f"sequential_t{time_ms}ms.csv")
                par_data = pd.read_csv(f"parallel_t{time_ms}ms.csv")
                
                # График решений
                ax1.plot(seq_data['x'], seq_data['numerical'], 'b-', linewidth=2, label='Последовательная')
                ax1.plot(par_data['x'], par_data['numerical'], 'r--', linewidth=2, label='Параллельная')
                ax1.plot(seq_data['x'], seq_data['analytical'], 'g:', linewidth=2, label='Аналитическая', alpha=0.8)
                ax1.set_xlabel('x')
                ax1.set_ylabel('u(x)')
                ax1.set_title(f'Решение уравнения диффузии (t={time_sec:.2f} с)')
                ax1.legend()
                ax1.grid(True, alpha=0.3)
                ax1.set_ylim(0.8, 2.2)
                
                # График ошибок
                ax2.plot(seq_data['x'], seq_data['error'], 'b-', linewidth=2, label='Ошибка (посл.)', alpha=0.7)
                ax2.plot(par_data['x'], par_data['error'], 'r-', linewidth=2, label='Ошибка (пар.)', alpha=0.7)
                ax2.set_xlabel('x')
                ax2.set_ylabel('Ошибка')
                ax2.set_title(f'Ошибки численных решений (t={time_sec:.2f} с)')
                ax2.legend()
                ax2.grid(True, alpha=0.3)
                
                print(f"Время t={time_sec:.2f}с:")
                print(f"  Последовательная - Макс. ошибка: {seq_data['error'].max():.6f}")
                print(f"  Параллельная    - Макс. ошибка: {par_data['error'].max():.6f}")
                
            elif files_exist[time_ms]['sequential']:
                # Только последовательная версия
                data = pd.read_csv(f"sequential_t{time_ms}ms.csv")
                
                ax1.plot(data['x'], data['numerical'], 'b-', linewidth=2, label='Численное решение')
                ax1.plot(data['x'], data['analytical'], 'r--', linewidth=2, label='Аналитическое решение')
                ax1.set_xlabel('x')
                ax1.set_ylabel('u(x)')
                ax1.set_title(f'Решение уравнения диффузии (t={time_sec:.2f} с)')
                ax1.legend()
                ax1.grid(True, alpha=0.3)
                ax1.set_ylim(0.8, 2.2)
                
                ax2.plot(data['x'], data['error'], 'g-', linewidth=2)
                ax2.set_xlabel('x')
                ax2.set_ylabel('Ошибка')
                ax2.set_title(f'Ошибка численного решения (t={time_sec:.2f} с)')
                ax2.grid(True, alpha=0.3)
                
                print(f"Время t={time_sec:.2f}с (последовательная):")
                print(f"  Максимальная ошибка: {data['error'].max():.6f}")
                
            elif files_exist[time_ms]['parallel']:
                # Только параллельная версия
                data = pd.read_csv(f"parallel_t{time_ms}ms.csv")
                
                ax1.plot(data['x'], data['numerical'], 'r-', linewidth=2, label='Численное решение')
                ax1.plot(data['x'], data['analytical'], 'b--', linewidth=2, label='Аналитическое решение')
                ax1.set_xlabel('x')
                ax1.set_ylabel('u(x)')
                ax1.set_title(f'Решение уравнения диффузии (t={time_sec:.2f} с)')
                ax1.legend()
                ax1.grid(True, alpha=0.3)
                ax1.set_ylim(0.8, 2.2)
                
                ax2.plot(data['x'], data['error'], 'g-', linewidth=2)
                ax2.set_xlabel('x')
                ax2.set_ylabel('Ошибка')
                ax2.set_title(f'Ошибка численного решения (t={time_sec:.2f} с)')
                ax2.grid(True, alpha=0.3)
                
                print(f"Время t={time_sec:.2f}с (параллельная):")
                print(f"  Максимальная ошибка: {data['error'].max():.6f}")
            
            plt.tight_layout()
            plt.show()

if __name__ == "__main__":
    show_comparison()