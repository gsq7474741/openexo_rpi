/**
 * @file precise_timer.cpp
 * 
 * @brief 高精度定时器实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "utils/precise_timer.h"
#include <iostream>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

PreciseTimer::PreciseTimer()
{
    _running = false;
    _interval_us = 0;
    _timer_thread = nullptr;
}

PreciseTimer::~PreciseTimer()
{
    stop();
}

bool PreciseTimer::start(uint32_t interval_us, TimerCallback callback)
{
    if (_running)
    {
        std::cerr << "PreciseTimer: 定时器已在运行" << std::endl;
        return false;
    }
    
    _interval_us = interval_us;
    _callback = callback;
    _running = true;
    
    // 创建定时器线程
    pthread_t* thread = new pthread_t;
    _timer_thread = thread;
    
    int result = pthread_create(thread, nullptr, _threadEntry, this);
    if (result != 0)
    {
        std::cerr << "PreciseTimer: 创建定时器线程失败" << std::endl;
        _running = false;
        delete thread;
        _timer_thread = nullptr;
        return false;
    }
    
    std::cout << "PreciseTimer: 定时器启动，间隔: " << interval_us << "us" << std::endl;
    return true;
}

void PreciseTimer::stop()
{
    if (!_running)
    {
        return;
    }
    
    _running = false;
    
    if (_timer_thread)
    {
        pthread_t* thread = static_cast<pthread_t*>(_timer_thread);
        pthread_join(*thread, nullptr);
        delete thread;
        _timer_thread = nullptr;
    }
    
    std::cout << "PreciseTimer: 定时器已停止" << std::endl;
}

bool PreciseTimer::isRunning() const
{
    return _running;
}

uint32_t PreciseTimer::getInterval() const
{
    return _interval_us;
}

void PreciseTimer::_timerThread()
{
    struct timespec req, rem;
    req.tv_sec = _interval_us / 1000000;
    req.tv_nsec = (_interval_us % 1000000) * 1000;
    
    while (_running)
    {
        // 高精度睡眠
        nanosleep(&req, &rem);
        
        // 调用回调函数
        if (_running && _callback)
        {
            _callback();
        }
    }
}

void* PreciseTimer::_threadEntry(void* arg)
{
    PreciseTimer* timer = static_cast<PreciseTimer*>(arg);
    timer->_timerThread();
    return nullptr;
}
