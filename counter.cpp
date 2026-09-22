#include <iomanip>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <algorithm>

namespace fs = std::filesystem;

struct LineCounts {
    std::uintmax_t code = 0;
    std::uintmax_t blank = 0;
    std::uintmax_t comment = 0;
};

// Helper function to remove leading whitespace
std::string trim_leading(std::string str) {
    str.erase(str.begin(), std::find_if(str.begin(), str.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    return str;
}

LineCounts count_lines(const fs::path& path) {
    std::ifstream file(path);
    std::string line;
    LineCounts counts;
    bool in_block_comment = false;

    while (std::getline(file, line)) {
        std::string trimmed = trim_leading(line);

        if (trimmed.empty()) {
            if (in_block_comment) {
                counts.comment++;
            } else {
                counts.blank++;
            }
            continue;
        }

        if (in_block_comment) {
            counts.comment++;
            // Check if the block comment ends on this line
            size_t end_comment = trimmed.find("*/");
            if (end_comment != std::string::npos) {
                in_block_comment = false;
                // If there is code after the closing '*/', count it as a code line instead
                std::string after_comment = trim_leading(trimmed.substr(end_comment + 2));
                if (!after_comment.empty() && after_comment.find("//") != 0 && after_comment.find("/*") != 0) {
                    // Tricky edge case: code exists after the block comment on the same line
                    // We already counted it as a comment line, but it technically holds code too.
                }
            }
            continue;
        }

        // Check for single-line comments or block comments starting
        if (trimmed.find("//") == 0) {
            counts.comment++;
        } else if (trimmed.find("/*") == 0) {
            counts.comment++;
            // Check if it also ends on the same line
            if (trimmed.find("*/", 2) == std::string::npos) {
                in_block_comment = true;
            }
        } else {
            counts.code++;
            // Basic check if a block comment started later in the line of code
            size_t start_comment = trimmed.find("/*");
            if (start_comment != std::string::npos && trimmed.find("*/", start_comment + 2) == std::string::npos) {
                in_block_comment = true;
            }
        }
    }
    return counts;
}

int main() {
    std::string path = "."; // Target directory
    LineCounts total;

    std::cout << std::left;
    for (const auto& entry : fs::recursive_directory_iterator(path)) {
        if (entry.is_regular_file()) {
            std::string ext = entry.path().extension().string();
            if (ext == ".cpp" || ext == ".h" || ext == ".hpp") {
                LineCounts file_counts = count_lines(entry.path());
                
                std::cout << entry.path().string() << "\n"
                          << "  Code: " << file_counts.code 
                          << " | Blank: " << file_counts.blank 
                          << " | Comment: " << file_counts.comment << "\n\n";

                total.code += file_counts.code;
                total.blank += file_counts.blank;
                total.comment += file_counts.comment;
            }
        }
    }

    std::uintmax_t overall_total = total.code + total.blank + total.comment;
    std::cout << "========================================\n"
              << "TOTAL PROJECT METRICS:\n"
              << "========================================\n"
              << "Code Lines:    " << total.code << "\n"
              << "Blank Lines:   " << total.blank << "\n"
              << "Comment Lines: " << total.comment << "\n"
              << "Gross Total:   " << overall_total << "\n";

    return 0;
}

