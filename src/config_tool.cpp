// ───────── config_tool：配置向导与 config / models / version 子命令，不联网 ─────────

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "CLI/CLI.hpp"
#include "log.h"
#include "config.h"

namespace {

constexpr const char* kVersion = "1.0.0";

fs::path resolve_config(const fs::path& explicit_file) {
    return explicit_file.empty() ? cfg::locateConfigFile("LodeChat") : explicit_file;
}

json read_config(const fs::path& file) {
    json config = cfg::defaultConfig();
    if (!fs::exists(file)) return config;
    try {
        json on_disk = cfg::loadJson(file);
        if (on_disk.is_object()) config = std::move(on_disk);
    } catch (const std::exception& e) {
        log_error(std::string("cannot read ") + file.string() + ": " + e.what());
        log_error("starting from defaults");
    }
    return config;
}

std::vector<std::string> model_list(const json& config) {
    std::vector<std::string> out;
    if (!config.contains("models")) return out;
    const json& m = config["models"];
    if (m.is_array()) {
        for (const auto& item : m) {
            if (item.is_string()) {
                std::string model = item.get<std::string>();
                if (!model.empty() &&
                    std::find(out.begin(), out.end(), model) == out.end()) {
                    out.push_back(std::move(model));
                }
            }
        }
    } else if (m.is_string()) {
        std::string model = m.get<std::string>();
        if (!model.empty()) out.push_back(std::move(model));
    }
    return out;
}

std::string ask(const std::string& label, const std::string& current) {
    std::cout << label;
    if (!current.empty()) std::cout << " [" << current << "]";
    std::cout << ": " << std::flush;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

std::string as_str(const json& config, const char* key) {
    if (config.contains(key) && config[key].is_string()) return config[key].get<std::string>();
    return {};
}

// ───────── 配置向导：直接回车保留当前值，保持原有交互流程 ─────────
int run_config_wizard(const fs::path& file) {
    json config = read_config(file);
    config["models"] = model_list(config);

    std::cout << "Config file: " << file.string() << "\n"
              << "Press Enter to keep the current value.\n\n";

    std::string value = ask("base_url", as_str(config, "base_url"));
    if (!value.empty()) config["base_url"] = value;

    std::cout << "api_key (input is hidden)";
    if (!as_str(config, "api_key").empty()) std::cout << " [keep current]";
    std::cout << ": " << std::flush;
    std::string key = read_masked();
    if (!key.empty()) config["api_key"] = key;

    value = ask("current_model", as_str(config, "current_model"));
    if (!value.empty()) {
        config["current_model"] = value;
        bool known = false;
        for (const auto& m : config["models"]) {
            if (m.is_string() && m.get<std::string>() == value) known = true;
        }
        if (!known) config["models"].push_back(value);
    }

    if (config["models"].is_array() && !config["models"].empty()) {
        std::cout << "\nmodels:";
        for (const auto& m : config["models"]) {
            if (m.is_string()) std::cout << " " << m.get<std::string>();
        }
        std::cout << "\n";
    }

    try {
        cfg::saveJson(file, config);
        std::cout << "\nConfiguration saved to " << file.string() << std::endl;
    } catch (const std::exception& e) {
        log_error(e.what());
        return 1;
    }
    return 0;
}

// ───────── 配置查看：只打印 JSON，不写盘 ─────────
int run_config_show(const fs::path& file) {
    std::cout << read_config(file).dump(4) << std::endl;
    return 0;
}

// ───────── 模型列出：打印配置文件中的模型列表与当前模型 ─────────
int run_models(const fs::path& file) {
    json config = read_config(file);
    const std::string current = as_str(config, "current_model");
    std::cout << "config: " << file.string() << "\n\n";
    for (const auto& model : model_list(config)) {
        std::cout << (model == current ? "* " : "  ") << model << "\n";
    }
    if (model_list(config).empty()) std::cout << "(none)\n";
    return 0;
}

int run_version() {
    std::cout << "LodeChat " << kVersion << "\n"
              << "C++20 · cpp-httplib · spdlog\n"
              << "build: " << __DATE__ << " " << __TIME__ << "\n";
    return 0;
}

}  // namespace

// ───────── 入口：CLI11 解析 -c/--config、--log-level、-v 与三个子命令 ─────────
int main(int argc, char** argv) {
    CLI::App app{"LodeChat · 配置向导与模型查看", "config_tool"};
    app.set_version_flag("-V,--version", kVersion);
    app.require_subcommand(0, 1);

    std::string config_path;
    std::string log_level = "info";
    int verbose = 0;
    app.add_option("-c,--config", config_path, "配置文件（env: LODECHAT_CONFIG）")
        ->envname("LODECHAT_CONFIG");
    app.add_option("--log-level", log_level, "trace|debug|info|warn|error|off");
    app.add_flag("-v,--verbose", verbose, "详细日志（可重复：-vv 更详细）");

    auto* config = app.add_subcommand("config", "生成或查看配置");
    bool show = false;
    config->add_flag("--show", show, "只打印当前配置");
    auto* models = app.add_subcommand("models", "列出已配置的模型");
    auto* version = app.add_subcommand("version", "版本与构建信息");

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) {
        return app.exit(e);
    }

    spdlog::level::level_enum level = parse_log_level(log_level);
    if (verbose >= 2) level = spdlog::level::debug;
    if (verbose >= 3) level = spdlog::level::trace;
    init_logger(level);

    if (version->parsed()) return run_version();

    fs::path file = resolve_config(config_path);
    if (file.empty()) {
        log_error("unable to determine config path");
        return 1;
    }

    if (models->parsed()) return run_models(file);
    if (show) return run_config_show(file);
    return run_config_wizard(file);
}
