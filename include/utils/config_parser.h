/**
 * @file config_parser.h
 * 
 * @brief 配置文件解析器
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H

#include <string>
#include <map>

/**
 * @brief 配置文件解析器类
 */
class ConfigParser
{
public:
    ConfigParser();
    virtual ~ConfigParser();
    
    /**
     * @brief 加载配置文件
     * 
     * @param filename 配置文件路径
     * @return 加载是否成功
     */
    bool loadConfig(const std::string& filename);
    
    /**
     * @brief 获取字符串值
     * 
     * @param key 键名
     * @param default_value 默认值
     * @return 配置值
     */
    std::string getString(const std::string& key, const std::string& default_value = "");
    
    /**
     * @brief 获取整数值
     * 
     * @param key 键名
     * @param default_value 默认值
     * @return 配置值
     */
    int getInt(const std::string& key, int default_value = 0);
    
    /**
     * @brief 获取浮点数值
     * 
     * @param key 键名
     * @param default_value 默认值
     * @return 配置值
     */
    float getFloat(const std::string& key, float default_value = 0.0f);
    
    /**
     * @brief 获取布尔值
     * 
     * @param key 键名
     * @param default_value 默认值
     * @return 配置值
     */
    bool getBool(const std::string& key, bool default_value = false);

private:
    std::map<std::string, std::string> _config_map;  ///< 配置映射表
    
    /**
     * @brief 去除字符串两端空白字符
     * 
     * @param str 输入字符串
     * @return 处理后的字符串
     */
    std::string _trim(const std::string& str);
};

#endif // CONFIG_PARSER_H
