/**
 * @file precise_timer.h
 * 
 * @brief 高精度定时器
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef PRECISE_TIMER_H
#define PRECISE_TIMER_H

#include <stdint.h>
#include <functional>

/**
 * @brief 定时器回调函数类型
 */
typedef std::function<void()> TimerCallback;

/**
 * @brief 高精度定时器类
 */
class PreciseTimer
{
public:
    PreciseTimer();
    virtual ~PreciseTimer();
    
    /**
     * @brief 启动定时器
     * 
     * @param interval_us 定时间隔（微秒）
     * @param callback 回调函数
     * @return 启动是否成功
     */
    bool start(uint32_t interval_us, TimerCallback callback);
    
    /**
     * @brief 停止定时器
     */
    void stop();
    
    /**
     * @brief 获取定时器是否正在运行
     * 
     * @return 是否正在运行
     */
    bool isRunning() const;
    
    /**
     * @brief 获取定时间隔
     * 
     * @return 定时间隔（微秒）
     */
    uint32_t getInterval() const;

private:
    bool _running;              ///< 是否正在运行
    uint32_t _interval_us;      ///< 定时间隔（微秒）
    TimerCallback _callback;    ///< 回调函数
    void* _timer_thread;        ///< 定时器线程
    
    /**
     * @brief 定时器线程函数
     */
    void _timerThread();
    
    /**
     * @brief 静态线程入口函数
     * 
     * @param arg 参数指针
     * @return 线程返回值
     */
    static void* _threadEntry(void* arg);
};

#endif // PRECISE_TIMER_H
