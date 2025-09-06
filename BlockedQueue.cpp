#include "BlockedQueue.h"

ThreadPool::ThreadPool() : m_thread_count(thread::hardware_concurrency() != 0 ? thread::hardware_concurrency() : 4),
                           m_thread_queues(m_thread_count) {}
                            // hardware_concurrency() - возвращает кол-во потоков которые физически могут выполняться одновременно

void ThreadPool::start()
{
    for (int i = 0; i < m_thread_count; i++)     // создается 4 потока
    {
        // в качестве функции входа передается метод threadFunc и все потоки складываются в вектор m_threads
        m_threads.emplace_back(&ThreadPool::threadFunc, this, i);   // передается индекс локальной очереди
    }
}

void ThreadPool::stop()
{
    for (int i = 0; i < m_thread_count; i++)
    {
        // кладем задачу-пустышку в каждую очередь для завершения потока
        task_type empty_task;
        m_thread_queues[i].push(empty_task);
    }
    for (auto& t : m_threads)
    {
        t.join();                   // дожидаемся завершения всех потоков
    }
}

res_type ThreadPool::push_task(FuncType f, int* arr, int left, int right)
{
    // вычисляем индекс очереди куда положим задачу
    int queue_to_push = m_index++ % m_thread_count;
    auto promise = std::make_shared<std::promise<void>>();      // устанавливаем счетких промисов
    auto res = promise->get_future();                           // дожидаемся его получения
    // формируем функтор
    task_type task = ([=]{ f(arr, left, right); promise->set_value(); });   // устанавливаем значение
    // кладем в очередь
    m_thread_queues[queue_to_push].push(task);
    return res;                                                 // возвращаем
}


void ThreadPool::threadFunc(int qindex)
{
    while (true)
    {
        task_type task_to_do;                       // обработка очередной задачи
        bool res;
        int i = 0;
        for (; i < m_thread_count; i++)
        {
            // попытка забрать задачу из любой очереди, начиная со своей
            if ((res = m_thread_queues[(qindex + i) % m_thread_count].fast_pop(task_to_do)))
            {
                break;
            }
        }
        if (!res)
        {
            // вызываем блокирующее получение очереди
            m_thread_queues[qindex].pop(task_to_do);
        } else if (!task_to_do)
        {
            // чтобы не допустить зависания потока кладем обратно задачу пустышку
            m_thread_queues[(qindex + i) % m_thread_count].push(task_to_do);
        }
        if (!task_to_do)
        {
            return;
        }
        task_to_do();                               // выполняем задачу вызвав функтор
    }
    
}

Requesthandler2::Requesthandler2()
{
    m_tpool.start();
}

Requesthandler2::~Requesthandler2()
{
    m_tpool.stop();
}

res_type Requesthandler2::pushRequest(FuncType f, int *arr, int left, int right)
{
    return m_tpool.push_task(f, arr, left, right);
}