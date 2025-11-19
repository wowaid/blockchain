import matplotlib.pyplot as plt
import pandas as pd
import os
import numpy as np

def show_comparison():
    print("Визуализация решения уравнения диффузии")
    print("=" * 50)
    
    sequential_exists = os.path.exists("sequential_result.csv")
    parallel_exists = os.path.exists("parallel_result.csv")
    
    if not sequential_exists and not parallel_exists:
        print("Файлы с результатами не найдены!")
        print("Сначала запустите C++ программу:")
        print("mpicxx -std=c++11 -o diffusion_solver diffusion_solver.cpp")
        print("# Для последовательной версии:")
        print("./diffusion_solver")
        print("# Для параллельной версии:")
        print("mpirun -np 4 ./diffusion_solver")
        return
    
    # Создаем графики
    plt.figure(figsize=(15, 10))
    
    if sequential_exists and parallel_exists:
        # Сравнение последовательной и параллельной версий
        seq_data = pd.read_csv("sequential_result.csv")
        par_data = pd.read_csv("parallel_result.csv")
        
        plt.subplot(2, 2, 1)
        plt.plot(seq_data['x'], seq_data['numerical'], 'b-', linewidth=2, label='Последовательная')
        plt.plot(par_data['x'], par_data['numerical'], 'r--', linewidth=2, label='Параллельная')
        plt.plot(seq_data['x'], seq_data['analytical'], 'g:', linewidth=1, label='Аналитическая', alpha=0.7)
        plt.xlabel('x')
        plt.ylabel('u(x)')
        plt.title('Сравнение решений')
        plt.legend()
        plt.grid(True, alpha=0.3)
        
        plt.subplot(2, 2, 2)
        difference = np.abs(seq_data['numerical'] - par_data['numerical'])
        plt.plot(seq_data['x'], difference, 'm-', linewidth=2)
        plt.xlabel('x')
        plt.ylabel('Разность')
        plt.title('Разность между последовательной и параллельной версиями')
        plt.grid(True, alpha=0.3)
        
        plt.subplot(2, 2, 3)
        plt.plot(seq_data['x'], seq_data['error'], 'g-', linewidth=2, label='Ошибка (посл.)')
        plt.plot(par_data['x'], par_data['error'], 'r-', linewidth=2, label='Ошибка (пар.)', alpha=0.7)
        plt.xlabel('x')
        plt.ylabel('Ошибка')
        plt.title('Ошибки численных решений')
        plt.legend()
        plt.grid(True, alpha=0.3)
        
        plt.subplot(2, 2, 4)
        x_center = seq_data['x'][len(seq_data)//2]
        idx_center = np.abs(seq_data['x'] - x_center).argmin()
        solutions = ['Аналитическая', 'Последовательная', 'Параллельная']
        values = [
            seq_data['analytical'][idx_center],
            seq_data['numerical'][idx_center], 
            par_data['numerical'][idx_center]
        ]
        colors = ['green', 'blue', 'red']
        bars = plt.bar(solutions, values, color=colors, alpha=0.7)
        plt.ylabel('u(x)')
        plt.title(f'Сравнение в точке x={x_center:.2f}')
        for bar, value in zip(bars, values):
            plt.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 0.01, 
                    f'{value:.4f}', ha='center', va='bottom')
        
        print("Статистика ошибок:")
        print(f"Последовательная - Макс. ошибка: {seq_data['error'].max():.6f}, Средняя: {seq_data['error'].mean():.6f}")
        print(f"Параллельная    - Макс. ошибка: {par_data['error'].max():.6f}, Средняя: {par_data['error'].mean():.6f}")
        
    elif sequential_exists:
        # Только последовательная версия
        data = pd.read_csv("sequential_result.csv")
        
        plt.subplot(1, 2, 1)
        plt.plot(data['x'], data['numerical'], 'b-', linewidth=2, label='Численное решение')
        plt.plot(data['x'], data['analytical'], 'r--', linewidth=2, label='Аналитическое решение')
        plt.xlabel('x')
        plt.ylabel('u(x)')
        plt.title('Решение уравнения диффузии (последовательная)')
        plt.legend()
        plt.grid(True, alpha=0.3)
        
        plt.subplot(1, 2, 2)
        plt.plot(data['x'], data['error'], 'g-', linewidth=2)
        plt.xlabel('x')
        plt.ylabel('Ошибка')
        plt.title('Ошибка численного решения')
        plt.grid(True, alpha=0.3)
        
        print(f"Статистика ошибок (последовательная):")
        print(f"Максимальная ошибка: {data['error'].max():.6f}")
        print(f"Средняя ошибка: {data['error'].mean():.6f}")
        
    elif parallel_exists:
        # Только параллельная версия
        data = pd.read_csv("parallel_result.csv")
        
        plt.subplot(1, 2, 1)
        plt.plot(data['x'], data['numerical'], 'r-', linewidth=2, label='Численное решение')
        plt.plot(data['x'], data['analytical'], 'b--', linewidth=2, label='Аналитическое решение')
        plt.xlabel('x')
        plt.ylabel('u(x)')
        plt.title('Решение уравнения диффузии (параллельная)')
        plt.legend()
        plt.grid(True, alpha=0.3)
        
        plt.subplot(1, 2, 2)
        plt.plot(data['x'], data['error'], 'g-', linewidth=2)
        plt.xlabel('x')
        plt.ylabel('Ошибка')
        plt.title('Ошибка численного решения')
        plt.grid(True, alpha=0.3)
        
        print(f"Статистика ошибок (параллельная):")
        print(f"Максимальная ошибка: {data['error'].max():.6f}")
        print(f"Средняя ошибка: {data['error'].mean():.6f}")
    
    plt.tight_layout()
    plt.show()

if __name__ == "__main__":
    show_comparison()