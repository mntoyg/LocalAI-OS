#include "cli/CLI.h"
#include "utils/Console.h"
#include "kernel/Syscall.h"

#include <iostream>
#include <string>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <vector>
#include <stdexcept>
#include <limits>

// ---------- utils ----------
static std::string trim(std::string s)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(),
        [](unsigned char ch){ return !std::isspace(ch); }));

    s.erase(std::find_if(s.rbegin(), s.rend(),
        [](unsigned char ch){ return !std::isspace(ch); }).base(), s.end());

    return s;
}

// Accepts decimal or 0x hex. Returns false instead of throwing, so a typo
// cannot take the kernel down the way a bare std::stoi would.
static bool parseNumber(const std::string& text, long& out)
{
    try
    {
        std::size_t consumed = 0;
        const long value = std::stol(text, &consumed, 0);

        if (consumed != text.size())
            return false;

        out = value;
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

static bool parseNonNegative(const std::string& text, long& out)
{
    return parseNumber(text, out) && out >= 0;
}

static bool parseNonNegativeInt(const std::string& text, int& out)
{
    try
    {
        std::size_t consumed = 0;
        const long long value = std::stoll(text, &consumed, 0);
        if (consumed != text.size() || value < 0 ||
            value > std::numeric_limits<int>::max())
            return false;

        out = static_cast<int>(value);
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

static bool parseTaskId(const std::string& text, int& out)
{
    return parseNonNegativeInt(text, out);
}

static std::string taskIdRangeError(const std::string& command)
{
    return command + ": pid must be between 0 and " +
           std::to_string(std::numeric_limits<int>::max());
}

static void showHelp()
{
    std::cout <<
    "Available commands:\n"
    "  ps\n"
    "  ps | grep <keyword>\n"
    "  n                          (run next task)\n"
    "  run | start                (start scheduler)\n"
    "  stop\n"
    "  top\n"
    "  sleep <pid> <ticks>\n"
    "  wake <pid>\n"
    "  kill <pid>\n"
    "  kill -9 <pid>\n"
    "  mem                        (memory summary)\n"
    "  mem map                    (block map)\n"
    "  alloc <pid> <bytes>\n"
    "  free <pid> <addr>          (addr accepts 0x hex)\n"
    "  touch <pid> <addr> <bytes> (sandbox access check)\n"
    "  quota <pid> <bytes>\n"
    "  strategy <first|best|worst>\n"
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
        if (!std::getline(std::cin, line))
        {
            kernel.stopScheduler();
            return;
        }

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

            int pid = 0;
            int ticks = 0;

            if (!parseTaskId(tokens[1], pid))
            {
                std::cout << taskIdRangeError("sleep") << '\n';
                continue;
            }

            if (!parseNonNegativeInt(tokens[2], ticks) || ticks < 1)
            {
                std::cout << "sleep: ticks must be between 1 and "
                          << std::numeric_limits<int>::max() << '\n';
                continue;
            }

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

            int pid = 0;

            if (!parseTaskId(tokens[1], pid))
            {
                std::cout << taskIdRangeError("wake") << '\n';
                continue;
            }

            Syscall::handle(kernel, SYS_WAKE, pid);
        }

        // ---------- kill ----------
        else if (cmd == "kill")
        {
            const bool forced = (tokens.size() == 3 && tokens[1] == "-9");

            if (forced || tokens.size() == 2)
            {
                int pid = 0;

                if (!parseTaskId(tokens[forced ? 2 : 1], pid))
                {
                    std::cout << taskIdRangeError("kill") << '\n';
                    continue;
                }

                Syscall::handle(kernel, SYS_KILL, pid);
            }
            else
            {
                std::cout << "Usage: kill <pid> | kill -9 <pid>\n";
            }
        }

        // ---------- memory ----------
        else if (cmd == "mem")
        {
            if (tokens.size() == 2 && tokens[1] == "map")
                Syscall::handle(kernel, SYS_MEMMAP);
            else if (tokens.size() == 1)
                Syscall::handle(kernel, SYS_MEMINFO);
            else
                std::cout << "Usage: mem | mem map\n";
        }

        // ---------- alloc ----------
        else if (cmd == "alloc")
        {
            int pid = 0;
            long bytes = 0;

            if (tokens.size() != 3)
            {
                std::cout << "Usage: alloc <pid> <bytes>\n";
                continue;
            }

            if (!parseTaskId(tokens[1], pid))
            {
                std::cout << taskIdRangeError("alloc") << '\n';
                continue;
            }

            if (!parseNonNegative(tokens[2], bytes))
            {
                std::cout << "Usage: alloc <pid> <bytes>\n";
                continue;
            }

            Syscall::handle(kernel, SYS_ALLOC, pid, bytes);
        }

        // ---------- free ----------
        else if (cmd == "free")
        {
            int pid = 0;
            long addr = 0;

            if (tokens.size() != 3)
            {
                std::cout << "Usage: free <pid> <addr>\n";
                continue;
            }

            if (!parseTaskId(tokens[1], pid))
            {
                std::cout << taskIdRangeError("free") << '\n';
                continue;
            }

            if (!parseNonNegative(tokens[2], addr))
            {
                std::cout << "Usage: free <pid> <addr>\n";
                continue;
            }

            Syscall::handle(kernel, SYS_FREE, pid, addr);
        }

        // ---------- touch (sandbox access check) ----------
        else if (cmd == "touch")
        {
            int pid = 0;
            long addr = 0;
            long bytes = 0;

            if (tokens.size() != 4)
            {
                std::cout << "Usage: touch <pid> <addr> <bytes>\n";
                continue;
            }

            if (!parseTaskId(tokens[1], pid))
            {
                std::cout << taskIdRangeError("touch") << '\n';
                continue;
            }

            if (!parseNonNegative(tokens[2], addr) ||
                !parseNonNegative(tokens[3], bytes))
            {
                std::cout << "Usage: touch <pid> <addr> <bytes>\n";
                continue;
            }

            Syscall::handle(kernel, SYS_TOUCH, pid, addr, bytes);
        }

        // ---------- quota ----------
        else if (cmd == "quota")
        {
            int pid = 0;
            long bytes = 0;

            if (tokens.size() != 3)
            {
                std::cout << "Usage: quota <pid> <bytes>\n";
                continue;
            }

            if (!parseTaskId(tokens[1], pid))
            {
                std::cout << taskIdRangeError("quota") << '\n';
                continue;
            }

            if (!parseNonNegative(tokens[2], bytes))
            {
                std::cout << "Usage: quota <pid> <bytes>\n";
                continue;
            }

            Syscall::handle(kernel, SYS_QUOTA, pid, bytes);
        }

        // ---------- allocation strategy ----------
        else if (cmd == "strategy")
        {
            if (tokens.size() != 2 || !kernel.setMemStrategy(tokens[1]))
                std::cout << "Usage: strategy <first|best|worst>\n";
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
