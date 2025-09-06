#pragma once
#include <queue>
#include <future>
#include <condition_variable>
#include <vector>
using namespace std;

// удобное определение для сокращения кода
typedef function<void()> task_type;
typedef future<void> res_type;
// тип указатель на функцию, которая является эталоном для функции задач
typedef void(*FuncType) (int*, int, int);

template<class T>
class BlockedQueue
{
private:
    mutex m_locker;
    queue<T> m_task_queue;              // очередь задач
    condition_variable m_notifier;      // уведомитель
public:
    void push(T& item)
    {
        lock_guard<mutex> l(m_locker);      // блокируется мьютекс
        m_task_queue.push(item);            // обычный потокобезопасный push
        m_notifier.notify_one();            // делаем оповещение чтобы поток вызваший pop() проснулся и забрал элемент из очереди
    }
    void pop(T& item)                       // блокирующий метод получения элемента из очереди
    {
        unique_lock<mutex> l(m_locker);     // блокируется мьютекс
        if (m_task_queue.empty())           // проверяется на наличие элементов
        {
            m_notifier.wait(l, [this] { return !m_task_queue.empty(); });    // ждем пока вызовут push()
        }
        item = m_task_queue.front();        // забираем элемент
        m_task_queue.pop();                 // удаляем из очереди
    }
    bool fast_pop(T& item)      // неблокирующий метод получения элемента из очереди, возвращает false если очередь пуста
    {
        lock_guard<mutex> l(m_locker);      // блокируется мьютекс
        if (m_task_queue.empty())           // проверяется на наличие элементов
        {
            return false;                   // просто выходим
        }
        item = m_task_queue.front();        // забираем элемент
        m_task_queue.pop();
        return true;
    }
};

// пул потоков
class ThreadPool
{
private:
    int m_thread_count;                 // кол-во потоков
    vector<thread> m_threads;           // потоки
    vector<BlockedQueue<task_type>> m_thread_queues;   // очереди задач для потоков
    int m_index;                        // для равномерного распределения задач
public:
    ThreadPool();
    void start();                                   // запуск
    void stop();                                    // остановка
    res_type push_task(FuncType f, int* arr, int left, int right);
    void threadFunc(int qindex);                              // функция входа для потока
};



class Requesthandler2                    // класс - посредник
{
private:
    ThreadPool m_tpool;                 // пул потоков
public:
    Requesthandler2();                   // запускает пул
    ~Requesthandler2();                  // останавливает пул
    res_type pushRequest(FuncType f, int* arr, int left, int right);
};