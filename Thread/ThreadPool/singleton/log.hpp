#pragma once
// c++17
#include <iostream>
#include <filesystem>
#include <sstream>
#include <memory>
#include <fstream>
#include <string>
#include <ctime>
#include <cstdio>
#include <sys/time.h>
#include "lock.hpp"
#include <unistd.h>

namespace mylog
{
    static std::string Path = "./log";
    static std::string Name_default = "log.txt";
    enum class loggrade
    {
        DEBUG,
        INFO,
        WARNING,
        ERROR,
        FATAL
    };

    std::string log_str(loggrade grade)
    {
        switch (grade)
        {
        case loggrade::DEBUG:
            return "debug";
        case loggrade::INFO:
            return "info";
        case loggrade::WARNING:
            return "warning";
        case loggrade::ERROR:
            return "error";
        case loggrade::FATAL:
            return "fatal";
        default:
            return "unknown";
        }
    }
    std::string getcurrenttime()
    {
        struct timeval timestamp;
        gettimeofday(&timestamp, nullptr);
        struct tm curtime;
        localtime_r(&(timestamp.tv_sec), &curtime);

        char nowtime[32];
        snprintf(nowtime, sizeof(nowtime), "%04d-%02d-%02d %02d:%02d:%02d",
                 curtime.tm_year + 1900,
                 curtime.tm_mon + 1,
                 curtime.tm_mday,
                 curtime.tm_hour,
                 curtime.tm_min,
                 curtime.tm_sec);
        return nowtime;
    }

    // print:
    // 1. monitor
    // 2. file
    class logstrategy
    {
    public:
        virtual ~logstrategy() = default;
        virtual void synclog(const std::string &message) = 0;
    };

    class MonitorStrategy : public logstrategy
    {
    public:
        virtual void synclog(const std::string &message) override
        {
            ph::mutexgraud temp(_lock);
            std::cerr << message << std::endl;
        }

    private:
        ph::mutex _lock;
    };

    class FileStrategy : public logstrategy
    {
    public:
        FileStrategy(const std::string &path, const std::string &name)
            : _path(path), _filename(name)
        {
            if (std::filesystem::exists(_path))
            {
                return;
            }
            try
            {
                std::filesystem::create_directories(_path);
            }
            catch (const std::filesystem::filesystem_error &e)
            {
                std::cerr << e.what() << std::endl;
            }
        }
        ~FileStrategy()
        {
        }
        virtual void synclog(const std::string &message) override
        {
            {
                ph::mutexgraud temp(_lock);
                if (!_path.empty() && _path.back() != '/')
                {
                    _path += "/";
                }
                std::string targetpath = _path + _filename;
                std::ofstream out(targetpath.c_str(), std::ios::app); // 追加方式
                if (!out.is_open())
                    return;
                out << message << std::endl;
                out.close();
            }
        }

    private:
        ph::mutex _lock;
        std::string _path;
        std::string _filename;
    };

    class File_LevelStrategy : public logstrategy
    {
    public:
        File_LevelStrategy(const std::string &path)
            : _path(path)
        {
            if (std::filesystem::exists(_path))
            {
                return;
            }
            try
            {
                std::filesystem::create_directories(_path);
            }
            catch (const std::filesystem::filesystem_error &e)
            {
                std::cerr << e.what() << std::endl;
            }
        }
        ~File_LevelStrategy()
        {
        }
        virtual void synclog(const std::string &message) override
        {
            if (!message.size())
                return;
            size_t secondpos_left = message.find('[');
            secondpos_left = message.find('[', secondpos_left + 1);
            size_t secondpos_right = message.find(']', secondpos_left);
            if (secondpos_left == std::string::npos || secondpos_right == std::string::npos || secondpos_left + 1 > secondpos_right)
            {
                std::cerr << " File_LevelStrategy error" << std::endl;
                return;
            }
            std::string filename = message.substr(secondpos_left + 1, secondpos_right - secondpos_left - 1);
            { // 临界区
                ph::mutexgraud temp(_lock);
                if (!_path.empty() && _path.back() != '/')
                {
                    _path += "/";
                }
                std::string target;
                target = _path + filename + ".txt";
                std::ofstream out(target.c_str(), std::ios::app); // 追加方式
                if (!out.is_open())
                    return;
                out << message << std::endl;
                out.close();
            }
        }

    private:
        ph::mutex _lock;
        std::string _path;
    };

    class Log
    {
    public:
        Log()
        {
            UseMonitorStrategy();
        }
        ~Log() {}

        // 采用RAII风格刷新
        class information
        {
        public:
            information(loggrade level, const std::string &path, size_t line, Log &logger)
                : _curtime(getcurrenttime()),
                  _level(level),
                  _pid(getpid()),
                  _path(path),
                  _line(line),
                  _logger(logger)
            {
                std::stringstream ss;
                ss << "[" << _curtime << "] "
                   << "[" << log_str(_level) << "] "
                   << "[" << _pid << "] "
                   << "[" << _path << "] "
                   << "[" << _line << "] "
                   << " - ";
                _loginfo = ss.str();
            }

            template <class T>
            information &operator<<(const T &info)
            {
                std::stringstream ss;
                ss << info;
                _loginfo += ss.str();
                return *this; // 返回当前对象, 方便下次继续使用<<
            }

            ~information()
            {
                if (_logger._strategy)
                {
                    _logger._strategy->synclog(_loginfo);
                }
            }

        private:
            std::string _curtime;
            loggrade _level;
            pid_t _pid;
            std::string _path;
            size_t _line;
            std::string _loginfo; // 一条完整的日志信息

            Log &_logger;
        };

        // information类外：
        // 故意以拷贝方式返回，这样在<<调用结束后information的生命周期结束，析构刷新
        information operator()(loggrade level, const std::string &path, size_t line)
        {
            return information(level, path, line, *this);
        }

        void UseMonitorStrategy()
        {
            _strategy = std::make_unique<MonitorStrategy>();
        }
        void UseFileStrategy(const std::string &path = Path, const std::string &filename = Name_default)
        {
            _strategy = std::make_unique<FileStrategy>(path, filename);
        }
        void UseFile_LevelStrategy(const std::string &path = Path)
        {
            _strategy = std::make_unique<File_LevelStrategy>(path);
        }

    private:
        std::unique_ptr<logstrategy> _strategy;
    };

    Log glogger;
#define LOG(type) glogger(type, __FILE__, __LINE__)
#define ENABLE_MONITOR_LOG_STRATEGY() glogger.UseMonitorStrategy()
#define ENABLE_FILE_LOG_STRATEGY_DEFAULT() glogger.UseFileStrategy()
#define ENABLE_FILE_LOG_STRATEGY(PATH, FILENAME) glogger.UseFileStrategy(PATH, FILENAME)
#define ENABLE_FILE_LEVEL_LOG_STRATEGY_DEFAULT() glogger.UseFile_LevelStrategy()
#define ENABLE_FILE_LEVEL_LOG_STRATEGY(PATH) glogger.UseFile_LevelStrategy(PATH)
};