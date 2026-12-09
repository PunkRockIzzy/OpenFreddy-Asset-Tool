#include <filesystem>
#include <expected>
#include <format>
#include <fstream>
#include <iostream>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

using nlohmann::json;

static constexpr std::string_view MANIFEST_PATH = "./manifest.json";

std::expected<json, std::string> read_json_file(const fs::path &path);

fs::path get_image_dump_dir_from_user();
fs::path get_sound_dump_dir_from_user();

void process_manifest(
    const json &manifest,
    const fs::path &imageDumpDir,
    const fs::path &outputDir
);

void process_directory(
    const json &directory,
    const fs::path &sourcePath,
    const fs::path &destPath,
    const std::string &defaultPrefix = ""
);

void copy_sounds(const fs::path &soundDumpDir, const fs::path &outputDir);

int main(int argc, char **argv) {
    // TODO: command line arguments
    // -image-path=[path]
    // -sound-path=[path]
    (void)argc;
    (void)argv;

    try {
        fs::path manifestPath{ MANIFEST_PATH };

        auto readResult = read_json_file(manifestPath);

        if (!readResult.has_value()) {
            std::println(
                "Failed to read manifest json file. ({})\n"
                "Please reacquire application files from source.",
                readResult.error()
            );

            return 1;
        }

        json manifestData{ std::move(*readResult) };

        fs::path imageDumpDir{ get_image_dump_dir_from_user() };
        fs::path soundDumpDir{ get_sound_dump_dir_from_user() };

        process_manifest(manifestData.at(0), imageDumpDir, "./output");
        copy_sounds(soundDumpDir, "./output/Sound");
    }
    catch (const std::runtime_error &e) {
        std::println("Unhandled exception during execution:\n{}", e.what());
        std::println("Application will now exit.");
        
        return 1;
    }
}

std::expected<json, std::string> read_json_file(const fs::path &path) {
    using err_t = std::unexpected<std::string>;
    
    if (!fs::is_regular_file(path)) {
        return err_t{
            std::format("\"{}\" does not name a file.", path.string())
        };
    }

    std::ifstream file{ path };

    if (!file.good()) {
        return err_t{
            std::format(
                "Failed opening input stream for file \"{}\".", path.string()
            )
        };
    }

    json out;

    file >> out;

    if (file.bad()) {
        return err_t{
            std::format(
                "Failed to read contents of file \"{}\".", path.string()
            )
        };
    }

    return out;
}

fs::path get_image_dump_dir_from_user() {
    while (true) {
        std::println(
            "Enter path of CTFAK 2.0 sorted image dump.\n"
            "(i.e. \"C:/Users/.../Five Nights at Freddys/Sorted Images\")"
        );

        std::print("-> ");
        
        std::string input;
        std::getline(std::cin, input);

        fs::path out{ input };

        if (!fs::is_directory(out)) {
            std::println(
                "Path \"{}\" does not name a directory.\n",
                out.string()
            );

            continue;
        }

        if (!fs::is_directory(out / "[0] Frame 17")) {
            std::println(
                "Path \"{}\" does not contain a valid sorted image dump.\n"
                "Ensure spelling is correct, and that you are entering the\n"
                "\"Sorted Images\" directory and not one of its roots.\n",
                out.string()
            );

            continue;
        }

        return out;
    }
}

fs::path get_sound_dump_dir_from_user() {
    while (true) {
        std::println(
            "Enter path of CTFAK 2.0 sound dump.\n"
            "(i.e. \"C:/Users/.../Five Nights at Freddys/Sounds\")"
        );

        std::print("-> ");
        
        std::string input;
        std::getline(std::cin, input);

        fs::path out{ input };

        if (!fs::is_directory(out)) {
            std::println(
                "Path \"{}\" does not name a directory.\n",
                out.string()
            );

            continue;
        }

        if (!fs::is_regular_file(out / "pirate song2.wav")) {
            std::println(
                "Path \"{}\" does not contain a valid sound dump.\n"
                "Ensure spelling is correct, and that you are entering the\n"
                "\"Sounds\" directory and not one of its roots.\n",
                out.string()
            );

            continue;
        }

        return out;
    }
}

void process_manifest(
    const json &manifest,
    const fs::path &imageDumpDir,
    const fs::path &outputDir
) {
    for (const auto &[key, value] : manifest.items()) {
        if (!value.is_object()) {
            throw std::runtime_error("Expected JSON root to be object");
        }

        fs::path sourceDir;

        if (key == "Art") {
            sourceDir = imageDumpDir;
        }
        else {
            throw std::runtime_error(
                std::format("Unknown manifest category \"{}\"", key)
            );
        }

        process_directory(value, sourceDir, outputDir / key);
    }
}

void process_directory(
    const json &directory,
    const fs::path &sourcePath,
    const fs::path &destPath,
    const std::string &defaultPrefix
) {
    fs::create_directories(destPath);

    std::string prefix = defaultPrefix;

    if (directory.contains("prefix")) {
        prefix += directory.at("prefix").get<std::string>();
    }
    
    for (const auto &[key, value] : directory.items()) {
        if (key == "prefix") {
            continue;
        }

        fs::path destination = destPath / key;

        if (value.is_object()) {    // This value is a subdirectory.
            process_directory(
                value,
                sourcePath,
                destination,
                prefix
            );
        }
        else if (value.is_string()) {
            fs::path source = sourcePath / prefix / value.get<std::string>();

            fs::copy_file(
                source,
                destination,
                fs::copy_options::overwrite_existing
            );
        }
        else {
            throw std::runtime_error(
                std::format("Unexpected JSON value at \"{}\"", key)
            );
        }
    }
}

void copy_sounds(const fs::path &soundDumpDir, const fs::path &outputDir) {
    fs::create_directories(outputDir);

    for (const auto &entry : fs::directory_iterator{ soundDumpDir }) {
        const fs::path &sourcePath = entry.path();
        
        if (!fs::is_regular_file(sourcePath)) {
            continue;
        }

        fs::path destination = outputDir / sourcePath.filename();

        fs::copy_file(
            sourcePath,
            destination,
            fs::copy_options::overwrite_existing
        );
    }
}
