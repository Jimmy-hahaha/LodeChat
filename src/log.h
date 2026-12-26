#pragma once
#include <cstdlib>
#include <string>
#include <vector>
#include <memory>
#include "spdlog/spdlog.h"
#include "../include/spdlog/sinks/basic_file_sink.h"
#include "../include/spdlog/sinks/null_sink.h"
#include "../include/spdlog/sinks/stdout_color_sinks.h"
#include "config.h"

// ───────── 日志：默认只写终端，不落盘；设 LODE_LOG_FILE 才写文件，LODE_LOG_CONSOLE=0 可关终端 ─────────
inline fs::path logFilePath() {
    if (const char* env = std::getenv("LODE_LOG_FILE"); env && *env) {
        return fs::path(env);
    }
    return fs::path();
}

// ───────── 日志级别：trace|debug|info|warn|error|off，未知值回退 info ─────────
inline spdlog::level::level_enum parse_log_level(const std::string& value) {
    if (value == "trace") return spdlog::level::trace;
    if (value == "debug") return spdlog::level::debug;
    if (value == "info") return spdlog::level::info;
    if (value == "warn" || value == "warning") return spdlog::level::warn;
    if (value == "error") return spdlog::level::err;
    if (value == "off" || value == "none") return spdlog::level::off;
    return spdlog::level::info;
}

inline void init_logger(spdlog::level::level_enum level = spdlog::level::info) {
    std::vector<spdlog::sink_ptr> sinks;
    fs::path file = logFilePath();
    if (!file.empty()) {
        try {
            sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(file.string()));
        } catch (const spdlog::spdlog_ex&) {
        }
    }

    const char* console_env = std::getenv("LODE_LOG_CONSOLE");
    bool console = !(console_env && (std::string(console_env) == "0" ||
                                     std::string(console_env) == "off"));
    if (console) {
        sinks.push_back(std::make_shared<spdlog::sinks::stderr_color_sink_mt>());
    }
    if (sinks.empty()) {
        sinks.push_back(std::make_shared<spdlog::sinks::null_sink_mt>());
    }

    auto logger = std::make_shared<spdlog::logger>("openai", sinks.begin(), sinks.end());
    logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    logger->set_level(level);
    logger->flush_on(spdlog::level::warn);
    spdlog::register_logger(logger);
}

// ───────── 输出封装：info / warn / error 三个级别，统一走 "openai" logger ─────────
inline void log_info(const std::string& msg) {
    auto logger = spdlog::get("openai");
    if (logger) logger->info("{}", msg);
    else spdlog::info("{}", msg);
}

inline void log_warn(const std::string& msg) {
    auto logger = spdlog::get("openai");
    if (logger) logger->warn("{}", msg);
    else spdlog::warn("{}", msg);
}

inline void log_error(const std::string& msg) {
    auto logger = spdlog::get("openai");
    if (logger) logger->error("{}", msg);
    else spdlog::error("{}", msg);
}
