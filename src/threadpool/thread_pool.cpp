#include "thread_pool.h"

ThreadPool::ThreadPool(int num_threads) : stop(false) {
    for (int i = 0; i < num_threads; i++) {
        workers.emplace_back([this]() {
            while (true) {
                function<void()> task;

                {
                    unique_lock<mutex> lock(this->queue_mutex);

                    this->condition.wait(lock, [this]() {
                        return this->stop || !this->tasks.empty();
                    });

                    if (this->stop && this->tasks.empty())
                        return;

                    task = move(this->tasks.front());
                    this->tasks.pop();
                }

                task();
            }
        });
    }
}

void ThreadPool::enqueue(function<void()> task) {
    {
        unique_lock<mutex> lock(queue_mutex);
        tasks.push(task);
    }
    condition.notify_one();
}

ThreadPool::~ThreadPool() {
    {
        unique_lock<mutex> lock(queue_mutex);
        stop = true;
    }

    condition.notify_all();

    for (thread &worker : workers)
        worker.join();
}