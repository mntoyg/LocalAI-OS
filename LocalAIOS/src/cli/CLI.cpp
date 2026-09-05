#include "cli/CLI.h"
#include "utils/Console.h"
#include "kernel/Syscall.h"

#include <iostream>
#include <string>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <vector>

// ---------- utils ----------
static std::string trim(std::string s)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(),
        [](unsigned char ch){ return !std::isspace(ch); }));

    s.erase(std::find_if(s.rbegin(), s.rend(),
        [](unsigned char ch){ return !std::isspace(ch); }).base(), s.end());

    return s;
}

static void showHelp()
{
    std::cout <<
    "Available commands:\n"
    "  ps\n"
    "  ps | grep <keyword>\n"
    "  n                     (run next task)\n"
    "  run | start           (start scheduler)\n"
    "  stop\n"
    "  top\n"
    "  sleep <pid> <ticks>\n"
    "  wake <pid>\n"
    "  kill <pid>\n"
    "  kill -9 <pid>\n"
    "  os\n"
    "  uptime\n"
    "  help\n"
    "  q\n";
}

// ---------- CLI ----------
void runCLI(Kernel& kernel)
{
    while (true)
    {
        {
            std::lock_guard<std::mutex> lock(gConsoleMutex);
            std::cout << "LocalAIOS > ";
        }

        std::string line;
        std::getline(std::cin, line);

        line = trim(line);

        if (line.empty())
            continue;

        // ---------- ps | grep ----------
        if (line.rfind("ps | grep", 0) == 0)
        {
            std::string keyword =
                trim(line.substr(std::string("ps | grep").length()));

            if (keyword.empty())
            {
                std::cout << "Usage: ps | grep <keyword>\n";
            }
            else
            {
                kernel.ps(keyword);
            }

            continue;
        }

        // ---------- tokenize ----------
        std::stringstream ss(line);
        std::vector<std::string> tokens;
        std::string tok;

        while (ss >> tok)
            tokens.push_back(tok);

        if (tokens.empty())
            continue;

        std::string cmd = tokens[0];

        // ---------- ps ----------
        if (cmd == "ps")
        {
            Syscall::handle(kernel, SYS_PS);
        }

        // ---------- next ----------
        else if (cmd == "n")
        {
            kernel.next();
        }

        // ---------- start scheduler ----------
        else if (cmd == "run" || cmd == "start")
        {
            kernel.startScheduler();
        }

        // ---------- stop scheduler ----------
        else if (cmd == "stop")
        {
            kernel.stopScheduler();
        }

        // ---------- top ----------
        else if (cmd == "top")
        {
            Syscall::handle(kernel, SYS_TOP);
        }

        // ---------- sleep ----------
        else if (cmd == "sleep")
        {
            if (tokens.size() != 3)
            {
                std::cout << "Usage: sleep <pid> <ticks>\n";
                continue;
            }

            int pid = std::stoi(tokens[1]);
            int ticks = std::stoi(tokens[2]);

            Syscall::handle(kernel, SYS_SLEEP, pid, ticks);
        }

        // ---------- wake ----------
        else if (cmd == "wake")
        {
            if (tokens.size() != 2)
            {
                std::cout << "Usage: wake <pid>\n";
                continue;
            }

            int pid = std::stoi(tokens[1]);

            Syscall::handle(kernel, SYS_WAKE, pid);
        }

        // ---------- kill ----------
        else if (cmd == "kill")
        {
            if (tokens.size() == 3 && tokens[1] == "-9")
            {
                int pid = std::stoi(tokens[2]);

                Syscall::handle(kernel, SYS_KILL, pid);
            }
            else if (tokens.size() == 2)
            {
                int pid = std::stoi(tokens[1]);

                Syscall::handle(kernel, SYS_KILL, pid);
            }
            else
            {
                std::cout << "Usage: kill <pid> | kill -9 <pid>\n";
            }
        }

        // ---------- os info ----------
        else if (cmd == "os")
        {
            kernel.showOSInfo();
        }

        // ---------- uptime ----------
        else if (cmd == "uptime")
        {
            std::cout << "System Uptime: "
                      << kernel.getUptime()
                      << " seconds\n";
        }

        // ---------- help ----------
        else if (cmd == "help")
        {
            showHelp();
        }

        // ---------- quit ----------
        else if (cmd == "q")
        {
            kernel.stopScheduler();

            std::cout << "System halted.\n";

            break;
        }

        else
        {
            std::cout << "Unknown Command\n";
        }
    }
}