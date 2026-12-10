#include "CpuCollector.h"
#include "MemCollector.h"
#include "DiskCollector.h"
#include "SystemSnapshot.h"
#include "NetCollector.h"
#include "ConsoleRenderer.h"
#include "ProcessCollector.h"
#include "Config.h"
#include "CliParser.h"
#include "FileLogger.h"
#include "ProcessFilter.h"
#include "ProcessLogger.h"
#include "ProcessAlertDetector.h"
#include <thread>
#include <vector>
#include <atomic>
#include <mutex>
#include <memory>
#include <csignal>
#include <iostream>
#include <chrono>

void dataCollectorWorker(SystemSnapshot &snapshot, std::mutex &mtx, std::atomic<bool> &running, unsigned int interval)
{
    std::vector<std::unique_ptr<IMetricCollector>> collectors;
    collectors.push_back(std::make_unique<CpuCollector>());
    collectors.push_back(std::make_unique<MemCollector>());
    collectors.push_back(std::make_unique<NetCollector>());
    collectors.push_back(std::make_unique<DiskCollector>());
    SystemSnapshot dummy;
    for (auto &c : collectors)
    {
        c->update(dummy);
    }

    while (running)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(interval));

        SystemSnapshot localSnapshot;
        for (auto &c : collectors)
        {
            c->update(localSnapshot);
        }
        {
            std::lock_guard<std::mutex> lock(mtx);
            snapshot = localSnapshot;
        }
    }
}

std::atomic<bool> g_running{true};
void signalHandler(int signum)
{
    (void)signum;
    g_running = false;
}

int main(int argc, char *argv[])
{
    Config config;
    if (!parseArguments(argc, argv, config))
    {
        std::cerr << "Error: invalid command-line arguments.\n";
        return 1;
    }
    if (config.helpRequested)
    {
        printHelp();
        return 0;
    }

    std::unique_ptr<FileLogger> systemLogger;
    if (!config.outputPath.empty())
    {
        systemLogger = std::make_unique<FileLogger>(config.outputPath);
        if (!(systemLogger->isOpen()))
        {
            std::cerr << "Error: Failed to open file: " << config.outputPath << '\n';
            return 1;
        }
    }
    std::unique_ptr<ConsoleRenderer> renderer;
    if (!config.headlessMode)
    {
        renderer = std::make_unique<ConsoleRenderer>(config.maxProcesses, config.colorEnabled);
    }

    std::unique_ptr<ProcessLogger> processLogger;
    if (!config.logPath.empty())
    {
        processLogger = std::make_unique<ProcessLogger>(config.logPath);
        if (!(processLogger->isOpen()))
        {
            std::cerr << "Error: Failed to open file: " << config.logPath << '\n';
            return 1;
        }
    }

    int exitCode = 0;
    SystemSnapshot snapshot;
    ProcessCollector processCollector;
    std::mutex mtx;
    std::signal(SIGINT, signalHandler);
    auto start = std::chrono::steady_clock::now();
    std::thread worker(dataCollectorWorker, std::ref(snapshot), std::ref(mtx), std::ref(g_running), config.intervalMs);
    while (g_running)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(config.intervalMs));
        auto now = std::chrono::steady_clock::now();
        auto elapsed = now - start;
        if (config.durationSec != 0 && elapsed >= std::chrono::seconds(config.durationSec))
        {
            g_running = false;
            break;
        }
        SystemSnapshot local;
        {
            std::lock_guard<std::mutex> lock(mtx);
            local = snapshot;
        }
        auto processes = processCollector.collect(config.sortMode);
        if (systemLogger)
        {
            systemLogger->log(local);
        }
        if (processLogger)
        {
            auto alertProcesses = processAlertDetector(
                processes, config.cpuThreshold, config.memThreshold);

            if (!processLogger->log(alertProcesses))
            {
                std::cerr << "Error: Failed to write process log\n";
                exitCode = 1;
                g_running = false;
                break;
            }
        }
        if (!config.nameFilter.empty())
        {
            processFilter(processes, config.nameFilter);
        }
        if (renderer)
        {
            renderer->renderDashboard(local, processes);
        }
    }
    worker.join();
    return exitCode;
}
