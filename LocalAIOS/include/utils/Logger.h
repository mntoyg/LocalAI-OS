#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>

enum class LogLevel {
    INFO,
    DEBUG,
    WARN,
    ERROR
};

class Logger {
public:
    static Logger& getInstance();

    void log(LogLevel level , const std::string& message);

    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);

private:   
    Logger();
    ~Logger();

    std::ofstream logFile;
    
    std::string levelToString(LogLevel level);
    std::string currentTimestamp();

    Logger(const Logger&) = delete;
    Logger& operator = (const Logger&) = delete;
};

#endif