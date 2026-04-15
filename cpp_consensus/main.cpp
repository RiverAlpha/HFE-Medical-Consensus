#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <nlohmann/json.hpp> 

#include "engine.hpp"

using json = nlohmann::json;

int main() {
    // 强制 Windows 终端使用 UTF-8 编码显示，屏蔽掉切换提示
    system("chcp 65001 > nul");
    
    std::string filepath = "decision_matrix.json"; // 指向你刚才生成的 Python 结果
    
    auto start_time = std::chrono::high_resolution_clock::now();

    // 1. JSON 反序列化
    std::ifstream f(filepath);
    if (!f.is_open()) {
        std::cerr << "❌ 无法打开 Python 生成的矩阵文件: " << filepath << std::endl;
        std::cerr << "请确保 decision_matrix.json 在当前工作目录下。" << std::endl;
        return 1;
    }

    json j_data;
    f >> j_data; 

    // 2. 内存装载
    std::vector<HesitantFuzzyElement> expert_matrix;
    expert_matrix.reserve(j_data.size()); 

    for (auto& el : j_data.items()) {
        HesitantFuzzyElement hfe;
        hfe.patch_id = el.key();
        hfe.values = el.value().get<std::vector<double>>(); 
        expert_matrix.push_back(hfe);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end_time - start_time;

    std::cout << "✅ C++ 成功接管 " << expert_matrix.size() << " 个跨语言局部专家! (耗时: " << duration.count() << " ms)\n";

    // 3. 启动引擎全链路
    ConsensusEngine engine(expert_matrix, 0.90, 0.05); // 设定共识阈值为 90%
    
    // -> 并发计算 O(N^2) 距离矩阵
    engine.buildDistanceMatrixConcurrent();
    engine.printMatrixPreview();

    // -> 动态聚类 (假设连通阈值为 0.15)
    auto clusters = engine.buildGranules(0.15);
    std::cout << "\n🎯 基于粒计算，专家们自动划分成了 " << clusters.size() << " 个意见阵营。\n";

    // -> 启动寻优迭代
    engine.runConsensusProcess();

    return 0;
}