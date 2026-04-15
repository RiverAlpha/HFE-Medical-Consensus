// 关键：包含自己的头文件，实现握手
#include "engine.hpp"

#include <iostream>
#include <cmath>
#include <thread>
#include <iomanip>
#include <numeric>
#include <algorithm>

// ==========================================
// UnionFind 并查集实现
// ==========================================
UnionFind::UnionFind(int n) : parent(n), rank(n, 0) {
    std::iota(parent.begin(), parent.end(), 0);
}

int UnionFind::find(int i) {
    if (parent[i] == i) return i;
    return parent[i] = find(parent[i]); 
}

void UnionFind::unite(int i, int j) {
    int root_i = find(i);
    int root_j = find(j);
    if (root_i != root_j) {
        if (rank[root_i] < rank[root_j]) {
            parent[root_i] = root_j;
        } else if (rank[root_i] > rank[root_j]) {
            parent[root_j] = root_i;
        } else {
            parent[root_j] = root_i;
            rank[root_i]++;
        }
    }
}

// ==========================================
// ConsensusEngine 核心实现
// ==========================================
ConsensusEngine::ConsensusEngine(const std::vector<HesitantFuzzyElement>& exp, double threshold, double step) 
    : experts(exp), num_experts(exp.size()), consensus_threshold(threshold), step_size(step) {
    distance_matrix.resize(num_experts * num_experts, 0.0);
}

// 距离计算：带乐观补齐的标准化欧氏距离
double ConsensusEngine::computeHFEDistance(const HesitantFuzzyElement& h1, const HesitantFuzzyElement& h2) {
    size_t l1 = h1.values.size();
    size_t l2 = h2.values.size();
    size_t L = std::max(l1, l2);
    if (L == 0) return 0.0;

    double sum_sq = 0.0;
    for (size_t i = 0; i < L; ++i) {
        double v1 = (i < l1) ? h1.values[i] : h1.values.back();
        double v2 = (i < l2) ? h2.values[i] : h2.values.back();
        sum_sq += (v1 - v2) * (v1 - v2);
    }
    return std::sqrt(sum_sq / L);
}

// 多线程任务
void ConsensusEngine::workerTask(int start_row, int end_row) {
    for (int i = start_row; i < end_row; ++i) {
        // 只算上三角，降低 50% 复杂度
        for (int j = i + 1; j < num_experts; ++j) {
            double dist = computeHFEDistance(experts[i], experts[j]);
            distance_matrix[i * num_experts + j] = dist;
            distance_matrix[j * num_experts + i] = dist; 
        }
        distance_matrix[i * num_experts + i] = 0.0; 
    }
}

// 启动并发计算
void ConsensusEngine::buildDistanceMatrixConcurrent() {
    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) num_threads = 4;

    std::vector<std::thread> threads;
    int rows_per_thread = num_experts / num_threads;
    int remainder = num_experts % num_threads;

    int current_start = 0;
    for (unsigned int t = 0; t < num_threads; ++t) {
        int rows_for_this_thread = rows_per_thread + (t < remainder ? 1 : 0);
        int current_end = current_start + rows_for_this_thread;
        threads.emplace_back(&ConsensusEngine::workerTask, this, current_start, current_end);
        current_start = current_end;
    }

    for (auto& th : threads) {
        if (th.joinable()) th.join();
    }
    std::cout << "⚡ 多线程距离矩阵初始化完毕! (线程数: " << num_threads << ")\n";
}

// 打印矩阵预览
void ConsensusEngine::printMatrixPreview() {
    std::cout << "📊 距离矩阵预览 (Top 5x5):\n";
    int preview_size = std::min(5, num_experts);
    for (int i = 0; i < preview_size; ++i) {
        for (int j = 0; j < preview_size; ++j) {
            std::cout << std::fixed << std::setprecision(4) << distance_matrix[i * num_experts + j] << "  ";
        }
        std::cout << "\n";
    }
}

// 基于并查集的动态聚类
std::vector<std::vector<int>> ConsensusEngine::buildGranules(double alpha_threshold) {
    UnionFind uf(num_experts);
    for (int i = 0; i < num_experts; ++i) {
        for (int j = i + 1; j < num_experts; ++j) {
            if (distance_matrix[i * num_experts + j] <= alpha_threshold) {
                uf.unite(i, j);
            }
        }
    }

    std::map<int, std::vector<int>> granules_map;
    for (int i = 0; i < num_experts; ++i) {
        int root = uf.find(i);
        granules_map[root].push_back(i);
    }

    std::vector<std::vector<int>> final_granules;
    for (auto& pair : granules_map) {
        final_granules.push_back(pair.second);
    }
    return final_granules;
}

// 以下为共识达成核心算法
double ConsensusEngine::getAverageScore(const HesitantFuzzyElement& h) {
    if (h.values.empty()) return 0.0;
    double sum = 0;
    for (double v : h.values) sum += v;
    return sum / h.values.size();
}

double ConsensusEngine::computeCollectiveCenter() {
    double total_score = 0;
    for (const auto& expert : experts) {
        total_score += getAverageScore(expert);
    }
    return total_score / num_experts;
}

double ConsensusEngine::computeGCI(double collective_center) {
    double max_distance = 0;
    for (const auto& expert : experts) {
        double dist = std::abs(getAverageScore(expert) - collective_center);
        max_distance = std::max(max_distance, dist);
    }
    return 1.0 - max_distance; 
}

void ConsensusEngine::runConsensusProcess() {
    int iteration = 0;
    int max_iterations = 50; 
    double total_cost = 0.0; 

    std::cout << "\n⚖️ 启动最小修改代价共识引擎...\n";
    std::cout << "------------------------------------------\n";

    while (iteration < max_iterations) {
        double collective_center = computeCollectiveCenter();
        double gci = computeGCI(collective_center);

        std::cout << "➡️ 迭代轮次 [" << iteration << "] | 全局共识度 GCI: " 
                  << std::fixed << std::setprecision(4) << gci 
                  << " | 全局中心: " << collective_center << "\n";

        if (gci >= consensus_threshold) {
            std::cout << "✅ 共识达标! 停止寻优。\n";
            break;
        }

        int worst_expert_idx = -1;
        double max_dist = -1.0;

        for (int i = 0; i < num_experts; ++i) {
            double dist = std::abs(getAverageScore(experts[i]) - collective_center);
            if (dist > max_dist) {
                max_dist = dist;
                worst_expert_idx = i;
            }
        }

        double current_avg = getAverageScore(experts[worst_expert_idx]);
        int adjustment_direction = (collective_center > current_avg) ? 1 : -1;
        
        std::cout << "   ⚠️ 微调分歧专家: " << experts[worst_expert_idx].patch_id 
                  << " (偏差: " << max_dist << ")\n";

        for (double& val : experts[worst_expert_idx].values) {
            val += adjustment_direction * step_size;
            val = std::max(0.0, std::min(1.0, val)); 
        }

        total_cost += step_size; 
        iteration++;
    }

    std::cout << "------------------------------------------\n";
    std::cout << "🏆 最终全局判断: 患病概率 = " << std::fixed << std::setprecision(4) << computeCollectiveCenter() << "\n";
    std::cout << "💸 总计迭代代价: " << total_cost << "\n\n";
}