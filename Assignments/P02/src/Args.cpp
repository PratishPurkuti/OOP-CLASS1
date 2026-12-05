#include "Args.h"
#include "Console.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
[[noreturn]] void fail(const std::string& message) {
    printError(message);
    printUsage();
    std::exit(1);
}

bool isImageFile(const std::string& filename) {
    auto extension = std::filesystem::path(filename).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char ch) { return std::tolower(ch); });
    return extension == ".png" || extension == ".jpg" ||
           extension == ".jpeg" || extension == ".bmp";
}

bool looksLikeOption(const std::string& token) {
    return token.size() > 1 && token[0] == '-' &&
           !std::isdigit(static_cast<unsigned char>(token[1]));
}

int parseInteger(const std::string& flag, const std::string& value) {
    std::size_t used = 0;
    try {
        const int number = std::stoi(value, &used);
        if (used == value.size())
            return number;
    } catch (const std::invalid_argument&) {
    } catch (const std::out_of_range&) {
    }
    fail("invalid integer for '" + flag + "': '" + value + "'");
}

struct Option {
    const char* name;
    const char* shortFlag;
    bool takesValue;
};

constexpr Option options[] = {
    {"grayscale", "-g", false},
    {"blur", "-l", false},
    {"flipH", "-h", false},
    {"flipV", "-v", false},
    {"brighten", "-b", true},
    {"rotate", "-r", true},
};
}  // namespace

Args Args::parse(int argc, char* argv[]) {
    if (argc < 2)
        fail("input and output files are required");
    if (argc < 3)
        fail("output file is required");

    Args args;
    args.input = argv[1];
    args.output = argv[2];
    if (!isImageFile(args.input))
        fail("input must be an image file (.png, .jpg, .jpeg, .bmp): '" + args.input + "'");
    if (!isImageFile(args.output))
        fail("output must be an image file (.png, .jpg, .jpeg, .bmp): '" + args.output + "'");

    for (int i = 3; i < argc; ++i) {
        const std::string token = argv[i];
        const auto equals = token.find('=');
        const std::string flag = token.substr(0, equals);
        const bool inlineValue = equals != std::string::npos;
        if (flag == "--open") {
            if (inlineValue)
                fail("'--open' does not take a value: '" + token + "'");
            args.open = true;
            continue;
        }

        const auto* option = std::find_if(std::begin(options), std::end(options),
            [&flag](const Option& entry) {
                return flag == entry.shortFlag || flag == std::string("--") + entry.name;
            });
        if (option == std::end(options))
            fail("unknown option '" + flag + "'");

        int number = 0;
        if (option->takesValue) {
            std::string value;
            if (inlineValue) {
                value = token.substr(equals + 1);
            } else if (i + 1 < argc) {
                value = argv[++i];
                if (looksLikeOption(value))
                    fail("'" + flag + "' expected a value but got option '" + value + "'");
            }
            if (value.empty())
                fail("'" + flag + "' requires an integer value");

            number = parseInteger(flag, value);
            if (std::string(option->name) == "brighten") {
                if (number < -255 || number > 255)
                    fail("'" + flag + "' must be in [-255, 255]: '" + value + "'");
            } else if (number != 0 && number != 90 && number != 180 && number != 270) {
                fail("'" + flag + "' must be one of {0, 90, 180, 270}: '" + value + "'");
            }
        } else if (inlineValue) {
            fail("'" + flag + "' does not take a value: '" + token + "'");
        }
        args.order.push_back({option->name, number});
    }

    return args;
}

void Args::print() const {
    std::cout << "INPUT   : " << input << '\n'
              << "OUTPUT  : " << output << '\n'
              << "ORDER   :";
    for (const auto& operation : order)
        std::cout << ' ' << operation.label();
    std::cout << '\n';
}
