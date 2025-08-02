/**
 * @file logger.cpp
 * 
 * @brief 日志记录器实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "utils/logger.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <sstream>

Logger::Logger() : _log_level(LOG_INFO), _initialized(false)
{
}

Logger::~Logger()
{
    if (_log_file.is_open())
    {
        _log_file.close();
    }
}

Logger& Logger::getInstance()
{
    static Logger instance;
    return instance;
}

bool Logger::init(const std::string& filename, LogLevel level)
{
    _log_level = level;
    
    _log_file.open(filename, std::ios::app);
    if (!_log_file.is_open())
    {
        std::cerr << "Logger: 无法打开日志文件: " << filename << std::endl;
        return false;
    }
    
    _initialized = true;
    info("Logger: 日志系统初始化成功");
    return true;
}

void Logger::log(LogLevel level, const std::string& message)
{
    if (!_initialized || level < _log_level)
    {
        return;
    }
    
    std::string timestamp = _getCurrentTime();
    std::string level_str = _getLevelString(level);
    
    std::string log_entry = "[" + timestamp + "] [" + level_str + "] " + message;
    
    // 输出到控制台
    std::cout << log_entry << std::endl;
    
    // 输出到文件
    if (_log_file.is_open())
    {
        _log_file << log_entry << std::endl;
        _log_file.flush();
    }
}

void Logger::debug(const std::string& message)
{
    log(LOG_DEBUG, message);
}

void Logger::info(const std::string& message)
{
    log(LOG_INFO, message);
}

void Logger::warning(const std::string& message)
{
    log(LOG_WARNING, message);
}

void Logger::error(const std::string& message)
{
    log(LOG_ERROR, message);
}

std::string Logger::_getLevelString(LogLevel level)
{
    switch (level)
    {
        case LOG_DEBUG:   return "DEBUG";
        case LOG_INFO:    return "INFO";
        case LOG_WARNING: return "WARN";
        case LOG_ERROR:   return "ERROR";
        default:          return "UNKNOWN";
    }
}

std::string Logger::_getCurrentTime()
{
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    
    return ss.str();
}
