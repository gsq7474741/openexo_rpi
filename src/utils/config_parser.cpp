/**
 * @file config_parser.cpp
 * 
 * @brief 配置文件解析器实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "utils/config_parser.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cctype>

ConfigParser::ConfigParser()
{
}

ConfigParser::~ConfigParser()
{
}

bool ConfigParser::loadConfig(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
    {
        std::cerr << "ConfigParser: 无法打开配置文件: " << filename << std::endl;
        return false;
    }
    
    _config_map.clear();
    std::string line;
    
    while (std::getline(file, line))
    {
        line = _trim(line);
        
        // 跳过空行和注释行
        if (line.empty() || line[0] == '#' || line[0] == ';')
        {
            continue;
        }
        
        // 查找等号分隔符
        size_t pos = line.find('=');
        if (pos != std::string::npos)
        {
            std::string key = _trim(line.substr(0, pos));
            std::string value = _trim(line.substr(pos + 1));
            
            _config_map[key] = value;
        }
    }
    
    file.close();
    std::cout << "ConfigParser: 加载配置文件成功，共 " << _config_map.size() << " 项配置" << std::endl;
    return true;
}

std::string ConfigParser::getString(const std::string& key, const std::string& default_value)
{
    auto it = _config_map.find(key);
    return (it != _config_map.end()) ? it->second : default_value;
}

int ConfigParser::getInt(const std::string& key, int default_value)
{
    auto it = _config_map.find(key);
    if (it != _config_map.end())
    {
        try
        {
            return std::stoi(it->second);
        }
        catch (const std::exception&)
        {
            std::cerr << "ConfigParser: 无法将 '" << it->second << "' 转换为整数" << std::endl;
        }
    }
    return default_value;
}

float ConfigParser::getFloat(const std::string& key, float default_value)
{
    auto it = _config_map.find(key);
    if (it != _config_map.end())
    {
        try
        {
            return std::stof(it->second);
        }
        catch (const std::exception&)
        {
            std::cerr << "ConfigParser: 无法将 '" << it->second << "' 转换为浮点数" << std::endl;
        }
    }
    return default_value;
}

bool ConfigParser::getBool(const std::string& key, bool default_value)
{
    auto it = _config_map.find(key);
    if (it != _config_map.end())
    {
        std::string value = it->second;
        std::transform(value.begin(), value.end(), value.begin(), ::tolower);
        
        if (value == "true" || value == "1" || value == "yes" || value == "on")
        {
            return true;
        }
        else if (value == "false" || value == "0" || value == "no" || value == "off")
        {
            return false;
        }
    }
    return default_value;
}

std::string ConfigParser::_trim(const std::string& str)
{
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
    {
        return "";
    }
    
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}
