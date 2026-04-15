#pragma once

#include <vector>
#include <string>
#include <map>

// 1. 核心底层数据结构：犹豫模糊元素 (HFE)
struct HesitantFuzzyElement {
    std::string patch_id;        // 专家标识
    std::vector<double> values;  // 概率集合
};

// 2. 高效的并查集数据结构 (用于 $O(1)$ 的动态聚类)
class UnionFind {
private:
    std::vector<int> parent;
    std::vector<int> rank;

public:
    UnionFind(int n);
    int find(int i);
    void unite(int i, int j);
};

// 3. 群决策共识引擎主类
class ConsensusEngine {
private:
    std::vector<HesitantFuzzyElement> experts;
    int num_experts;
    std::vector<double> distance_matrix; // 1D 内存对齐的距离矩阵

    double consensus_threshold; // 达成共识的全局阈值
    double step_size;           // 最小修改代价的微调步长

    // 内部计算逻辑
    static double computeHFEDistance(const HesitantFuzzyElement& h1, const HesitantFuzzyElement& h2);
    void workerTask(int start_row, int end_row);
    
    // 共识检测逻辑
    double getAverageScore(const HesitantFuzzyElement& h);
    double computeCollectiveCenter();
    double computeGCI(double collective_center);

public:
    // 构造函数
    ConsensusEngine(const std::vector<HesitantFuzzyElement>& exp, double threshold = 0.85, double step = 0.05);

    // 核心公开接口
    void buildDistanceMatrixConcurrent();
    void printMatrixPreview();
    
    // 动态聚类接口
    std::vector<std::vector<int>> buildGranules(double alpha_threshold);
    
    // 最小代价寻优接口
    void runConsensusProcess();
};