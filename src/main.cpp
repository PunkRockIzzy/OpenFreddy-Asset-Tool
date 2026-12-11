#include "version.hpp"

#include <chrono>
#include <filesystem>
#include <expected>
#include <format>
#include <fstream>
#include <iostream>
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;
namespace chrono = std::chrono;

using Clock = chrono::steady_clock;
using TimePoint = chrono::steady_clock::time_point;
using nlohmann::json;

static constexpr std::string_view MANIFEST_PATH = "./manifest.json";

std::size_t artAssetVerifyCount = 0;
std::size_t soundAssetVerifyCount = 0;

std::size_t artAssetCopiedCount = 0;
std::size_t soundAssetCopiedCount = 0;

std::expected<json, std::string> read_json_file(const fs::path &path);

fs::path get_image_dump_dir_from_user();

fs::path get_sound_dump_dir_from_user();

std::optional<std::string> verify_image_dump_dir(
    const json &manifest,
    const fs::path &imageDumpDir
);

std::optional<std::string> verify_sound_dump_dir(
    const json &manifest,
    const fs::path &soundDumpDir
);

std::optional<std::string> process_manifest_image(
    const json &manifest,
    const fs::path &imageDumpDir,
    const fs::path &outputDir
);

std::optional<std::string> process_directory_image(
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
        std::println("OpenFreddy Asset Tool v{}.{}\n\n", ver::MAJOR, ver::MINOR);
        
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

        fs::path imageDumpDir;
        fs::path soundDumpDir;

        imageDumpDir = get_image_dump_dir_from_user();

        auto imageResult = verify_image_dump_dir(
            manifestData.at(0),
            imageDumpDir
        );

        if (imageResult) {
            throw std::runtime_error(imageResult.value());
        }
        
        soundDumpDir = get_sound_dump_dir_from_user();
        
        auto soundResult = verify_sound_dump_dir(
            manifestData.at(0),
            soundDumpDir
        );

        if (soundResult) {
            throw std::runtime_error(soundResult.value());
        }

        TimePoint timeStart = Clock::now();

        auto imageProcResult = process_manifest_image(
            manifestData.at(0),
            imageDumpDir,
            fs::absolute("./output")
        );

        if (imageProcResult) {
            throw std::runtime_error(imageProcResult.value());
        }
        
        copy_sounds(soundDumpDir, fs::absolute("./output"));

        TimePoint timeEnd = Clock::now();

        chrono::milliseconds timeLength =
        duration_cast<chrono::milliseconds>(timeEnd - timeStart);

        chrono::hh_mm_ss timeFormat{ timeLength };

        std::println(
            "Copied {} of {} art assets and {} of {} sound assets in {}.{}s.",
            artAssetCopiedCount, artAssetVerifyCount,
            soundAssetCopiedCount, soundAssetVerifyCount,
            timeFormat.seconds().count(), timeFormat.subseconds().count()
        );
    }
    catch (const std::runtime_error &e) {
        std::println("Unhandled exception during execution:\n{}", e.what());
        std::println("Application will now exit.");
        
        return 1;
    }
}

std::expected<json, std::string> read_json_file(const fs::path &path) {
    using err_t = std::unexpected<std::string>;

    std::println("Reading manifest.json...");
    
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

std::optional<std::string> process_manifest_image(
    const json &manifest,
    const fs::path &imageDumpDir,
    const fs::path &outputDir
) {
    if (!manifest.is_object()) {
        return "Expected JSON root to be an object";
    }

    if (!manifest.contains("Art")) {
        return "Manifest is corrupted (missing \"Art\")";
    }

    fs::path dir = outputDir / "Art";

    auto result = process_directory_image(
        manifest.at("Art"),
        imageDumpDir,
        dir
    );

    if (result) {
        return result;
    }

    return std::nullopt;
}

std::optional<std::string> process_directory_image(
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
            process_directory_image(
                value,
                sourcePath,
                destination,
                prefix
            );
        }
        else if (value.is_string()) {
            fs::path source = sourcePath / prefix / value.get<std::string>();

            bool result = fs::copy_file(
                source,
                destination,
                fs::copy_options::overwrite_existing
            );

            if (!result) {
                std::println(
                    "Failed to copy file.\nSource: {}\nDestination: {}",
                    source.string(),
                    destination.string()
                );
            }
            else {
                std::println(
                    "Copied file.\nSource: {}\nDestination: {}",
                    source.string(),
                    destination.string()
                );

                ++artAssetCopiedCount;
            }
        }
        else {
            return std::format("Unexpected JSON value at \"{}\"", key);
        }
    }

    return std::nullopt;
}

void copy_sounds(const fs::path &soundDumpDir, const fs::path &outputDir) {
    fs::path dir = outputDir / "Sound";
    
    fs::create_directories(dir);

    for (const auto &entry : fs::directory_iterator{ soundDumpDir }) {
        const fs::path &sourcePath = entry.path();
        
        if (!fs::is_regular_file(sourcePath)) {
            continue;
        }

        fs::path destination = dir / sourcePath.filename();

        bool result = fs::copy_file(
            sourcePath,
            destination,
            fs::copy_options::overwrite_existing
        );

        if (!result) {
            std::println(
                "Failed to copy file.\nSource: {}\nDestination: {}",
                sourcePath.string(),
                destination.string()
            );
        }
        else {
            std::println(
                "Copied file.\nSource: {}\nDestination: {}",
                sourcePath.string(),
                destination.string()
            );

            ++soundAssetCopiedCount;
        }
    }
}

std::optional<std::string> verify_manifest_art_path(
    const json &directory,
    const fs::path &sourcePath,
    const std::string &prefix
) {
    std::string currentPrefix = prefix;

    if (directory.contains("prefix")) {
        currentPrefix += directory.at("prefix").get<std::string>();
    }

    for (const auto &[key, value] : directory.items()) {
        if (key == "prefix") {
            continue;
        }

        if (value.is_object()) {
            auto result = verify_manifest_art_path(
                value,
                sourcePath,
                currentPrefix
            );

            if (result) {
                return result;
            }
        }
        else if (value.is_string()) {
            fs::path source = sourcePath / currentPrefix / value.get<std::string>();

            if (!fs::is_regular_file(source)) {
                return std::format(
                    "Missing required asset: {}", source.string()
                );
            }

            ++artAssetVerifyCount;
        }
        else {
            return std::format("Unexpected JSON value at \"{}\"", key);
        }
    }

    return std::nullopt;
}

std::optional<std::string> verify_image_dump_dir(
    const json &manifest,
    const fs::path &imageDumpDir
) {
    if (!manifest.is_object()) {
        return "Expected JSON root to be object";
    }

    if (!manifest.contains("Art")) {
        return "Manifest is corrupted (missing \"Art\")";
    }
    
    auto result = verify_manifest_art_path(
        manifest.at("Art"),
        imageDumpDir,
        ""
    );

    if (result) {
        return result;
    }

    return std::nullopt;
}

std::optional<std::string> verify_manifest_sound_path(
    const json &soundRoot,
    const fs::path &soundDumpDir
) {
    if (!soundRoot.is_array()) {
        return "Expected \"Sound\" to be array";
    }

    for (const auto &[index, value] : soundRoot.items()) {
        if (!value.is_string()) {
            return std::format(
                "Unexpected JSON value: {}",
                value.get<std::string>()
            );
        }

        fs::path source = soundDumpDir / value;

        if (!fs::is_regular_file(source)) {
            return std::format("Missing required asset: {}", source.string());
        }

        ++soundAssetVerifyCount;
    }
    
    return std::nullopt;
}

std::optional<std::string> verify_sound_dump_dir(
    const json &manifest,
    const fs::path &soundDumpDir
) {
    if (!manifest.is_object()) {
        return "Expected JSON root to be object";
    }

    if (!manifest.contains("Sound")) {
        return "Manifest is corrupted (missing \"Sound\")";
    }

    auto result = verify_manifest_sound_path(
        manifest.at("Sound"),
        soundDumpDir
    );

    if (result) {
        return result;
    }

    return std::nullopt;
}
