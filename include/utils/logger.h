/**
 * @file logger.h
 * 
 * @brief 日志记录器
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>

/**
 * @brief 日志级别
 */
enum LogLevel
{
    LOG_DEBUG = 0,
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR
};

/**
 * @brief 日志记录器类
 */
class Logger
{
public:
    static Logger& getInstance();
    
    /**
     * @brief 初始化日志记录器
     * 
     * @param filename 日志文件名
     * @param level 日志级别
     * @return 初始化是否成功
     */
    bool init(const std::string& filename, LogLevel level = LOG_INFO);
    
    /**
     * @brief 记录日志
     * 
     * @param level 日志级别
     * @param message 日志消息
     */
    void log(LogLevel level, const std::string& message);
    
    /**
     * @brief 记录调试信息
     * 
     * @param message 日志消息
     */
    void debug(const std::string& message);
    
    /**
     * @brief 记录信息
     * 
     * @param message 日志消息
     */
    void info(const std::string& message);
    
    /**
     * @brief 记录警告
     * 
     * @param message 日志消息
     */
    void warning(const std::string& message);
    
    /**
     * @brief 记录错误
     * 
     * @param message 日志消息
     */
    void error(const std::string& message);

private:
    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    std::ofstream _log_file;    ///< 日志文件流
    LogLevel _log_level;        ///< 当前日志级别
    bool _initialized;          ///< 是否已初始化
    
    /**
     * @brief 获取日志级别字符串
     * 
     * @param level 日志级别
     * @return 级别字符串
     */
    std::string _getLevelString(LogLevel level);
    
    /**
     * @brief 获取当前时间字符串
     * 
     * @return 时间字符串
     */
    std::string _getCurrentTime();
};

// 便捷宏定义
#define LOG_DEBUG(msg) Logger::getInstance().debug(msg)
#define LOG_INFO(msg) Logger::getInstance().info(msg)
#define LOG_WARNING(msg) Logger::getInstance().warning(msg)
#define LOG_ERROR(msg) Logger::getInstance().error(msg)

#endif // LOGGER_H
