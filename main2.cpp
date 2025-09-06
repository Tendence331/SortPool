#include <thread>
#include <iostream>
#include <future>
#include <chrono>
#include "BlockedQueue.h"
using namespace std;

// быстрая сортировка с многопоточностью и однопоточным выполеннием

bool make_thread = true;    // флаг для указания функции запускать вычисления в потоке

Requesthandler2 rh;
void quickSort(int *array, int left, int right)
{
    if (left >= right)
    {
        return;
    }
    long left_bound = left;
    long right_bound = right;
    long middle = array[(left_bound + right_bound) / 2];
    
    do
    {
        while (array[left_bound] < middle)
        {
            left_bound++;
        }
        while (array[right_bound] > middle)
        {
            right_bound--;
        }
        // меняем элементы местами
        if (left_bound <= right_bound)
        {
            swap(array[left_bound], array[right_bound]);
            left_bound++;
            right_bound--;
        }
    } while (left_bound <= right_bound);

    if (make_thread && (right_bound - left >= 1000000))
    {
        auto f = rh.pushRequest(quickSort, array, left, right_bound);
        quickSort(array, left_bound, right);
        f.wait();
    }
    else
    {
        // запускаем обе части синхронно
        quickSort(array, left, right_bound);
        quickSort(array, left_bound, right);
    }
    
}

void printArr(int* arr, long arr_size)
{
    for (int i = 0; i < arr_size; i++)
    {
        cout << arr[i] << " ";
    }
    cout << endl;
}


int main()
{
    srand(0);
    long arr_size = 10000000;
    int *array = new int[arr_size];
    for (long i = 0; i < arr_size; i++)
    {
        array[i] = rand() % 500000;
    }
    
    // многопоточный запуск
    auto started = chrono::high_resolution_clock::now();
    quickSort(array, 0, arr_size);
    auto finished = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = finished - started;
    printf("Время в пуле: %f seconds\n", elapsed.count());
    
    // printArr(array, arr_size);           // вывод для визуальной проверки
    for (long i = 0; i < arr_size - 1; i++)
    {
        if (array[i] > array[i + 1])
        {
            cout << "Несортировано" << endl;
            break;
        }
    }
    for (long i = 0; i < arr_size; i++)
    {
        array[i] = rand() % 500000;
    }
    //однопоточный запуск
    make_thread = false;
    started = chrono::high_resolution_clock::now();
    quickSort(array, 0, arr_size);
    finished = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed2 = finished - started;
    printf("Время в одном потоке: %f seconds\n", elapsed2.count());
    delete[] array;


    return 0;
}