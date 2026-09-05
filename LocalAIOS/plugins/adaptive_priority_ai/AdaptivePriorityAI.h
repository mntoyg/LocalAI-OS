#pragma once 
#include "../../include/plugin/AIPlugin.h" 

class AdaptivePriorityAI : public AIPlugin { 
public:  
    const char* name() const override;
    void analyze(std::vector<std::shared_ptr<Task>>& queue) override;
};