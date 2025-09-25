#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

// 支持的图片文件扩展名
const std::vector<std::string> supported_extensions = {
    ".jpg", ".jpeg", ".png", ".bmp", ".tiff", ".gif"
};

/**
 * 检查文件是否为支持的图片类型
 * @param file_path 文件路径
 * @return 是否为支持的图片类型
 */
bool is_image_file(const std::string& file_path) {
    std::string ext = fs::path(file_path).extension().string();
    // 转换为小写
    for (char &c : ext) c = tolower(c);
    return std::find(supported_extensions.begin(), supported_extensions.end(), ext) != supported_extensions.end();
}

/**
 * 压缩单个图片
 * @param input_path 输入图片路径
 * @param output_path 输出图片路径
 * @param quality 压缩质量 (0-100, 越高质量越好)
 * @return 是否压缩成功
 */
bool compress_image(const std::string& input_path, const std::string& output_path, int quality = 80) {
    // 检查输入文件是否存在
    if (!fs::exists(input_path)) {
        std::cerr << "错误: 输入文件不存在 - " << input_path << std::endl;
        return false;
    }

    // 读取图片
    cv::Mat image = cv::imread(input_path);
    if (image.empty()) {
        std::cerr << "错误: 无法读取图片 - " << input_path << std::endl;
        return false;
    }

    // 创建输出目录（如果不存在）
    fs::create_directories(fs::path(output_path).parent_path());

    // 设置压缩参数
    std::vector<int> compression_params;
    std::string output_ext = fs::path(output_path).extension().string();
    for (char &c : output_ext) c = tolower(c);

    if (output_ext == ".jpg" || output_ext == ".jpeg") {
        compression_params.push_back(cv::IMWRITE_JPEG_QUALITY);
        compression_params.push_back(quality); // 0-100，越高质量越好
    } else if (output_ext == ".png") {
        compression_params.push_back(cv::IMWRITE_PNG_COMPRESSION);
        compression_params.push_back(9 - quality / 11); // PNG压缩级别0-9，这里映射质量到压缩级别
    } else if (output_ext == ".webp") {
        compression_params.push_back(cv::IMWRITE_WEBP_QUALITY);
        compression_params.push_back(quality);
    }

    // 保存压缩后的图片
    bool success = cv::imwrite(output_path, image, compression_params);
    if (!success) {
        std::cerr << "错误: 无法保存压缩图片 - " << output_path << std::endl;
        return false;
    }

    // 计算压缩前后的大小
    uintmax_t original_size = fs::file_size(input_path);
    uintmax_t compressed_size = fs::file_size(output_path);
    double compression_ratio = static_cast<double>(compressed_size) / original_size * 100;

    std::cout << "压缩成功: " << input_path << " -> " << output_path << std::endl;
    std::cout << "原始大小: " << original_size << " bytes, 压缩后: " << compressed_size << " bytes (" 
              << std::fixed << std::setprecision(1) << compression_ratio << "% of original)" << std::endl;

    return true;
}

/**
 * 批量压缩文件夹中的所有图片
 * @param input_dir 输入文件夹路径
 * @param output_dir 输出文件夹路径
 * @param quality 压缩质量 (0-100, 越高质量越好)
 * @param recursive 是否递归处理子文件夹
 */
void batch_compress_images(const std::string& input_dir, const std::string& output_dir, 
                          int quality = 80, bool recursive = true) {
    if (!fs::exists(input_dir) || !fs::is_directory(input_dir)) {
        std::cerr << "错误: 输入目录不存在或不是一个目录 - " << input_dir << std::endl;
        return;
    }

    // 创建输出目录
    fs::create_directories(output_dir);

    int total_files = 0;
    int success_count = 0;

    // 遍历目录
    for (const auto& entry : fs::directory_iterator(input_dir)) {
        if (entry.is_directory() && recursive) {
            // 处理子目录
            std::string subdir_name = entry.path().filename().string();
            std::string new_input_dir = input_dir + "/" + subdir_name;
            std::string new_output_dir = output_dir + "/" + subdir_name;
            
            std::cout << "\n处理子目录: " << new_input_dir << std::endl;
            batch_compress_images(new_input_dir, new_output_dir, quality, recursive);
        } 
        else if (entry.is_regular_file() && is_image_file(entry.path().string())) {
            // 处理图片文件
            total_files++;
            std::string input_path = entry.path().string();
            std::string relative_path = fs::relative(input_path, input_dir).string();
            std::string output_path = output_dir + "/" + relative_path;

            if (compress_image(input_path, output_path, quality)) {
                success_count++;
            }
        }
    }

    std::cout << "\n目录处理完成: " << input_dir << std::endl;
    std::cout << "总计: " << total_files << " 个图片文件, 成功压缩: " << success_count << " 个" << std::endl;
}

int main(int argc, char**argv) {
    // 示例用法
    std::string input_path = "input_images";    // 输入图片或文件夹路径
    std::string output_path = "compressed_images"; // 输出图片或文件夹路径
    int quality = 70;                           // 压缩质量
    bool is_batch = true;                       // 是否批量处理
    bool recursive = true;                      // 是否递归处理子文件夹

    // 可以根据命令行参数修改上述变量
    // 这里省略命令行参数解析代码，实际应用中可以添加

    if (is_batch) {
        std::cout << "开始批量压缩图片，输入目录: " << input_path 
                  << ", 输出目录: " << output_path 
                  << ", 质量: " << quality << std::endl;
        batch_compress_images(input_path, output_path, quality, recursive);
    } else {
        std::cout << "开始压缩单个图片，输入: " << input_path 
                  << ", 输出: " << output_path 
                  << ", 质量: " << quality << std::endl;
        compress_image(input_path, output_path, quality);
    }

    return 0;
}

