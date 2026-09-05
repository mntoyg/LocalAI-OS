#pragma once;
#include <vector>
#include <memory>

class Task;

class AIPlugin { 
public:
    virtual ~AIPlugin() = default;
    virtual const char* name() const = 0;
    virtual void analyze(std::vector<std::shared_ptr<Task>>& queue) = 0;
};