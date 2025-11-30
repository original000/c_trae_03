#include "VectorDB.h"
#include <iostream>
#include <random>
#include <chrono>

// 生成随机128维向量
void generate_random_vector(float* vector) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dis(-1.0f, 1.0f);

    for (int i = 0; i < DIM; ++i) {
        vector[i] = dis(gen);
    }
}

int main() {
    // 创建VectorDB实例，默认使用内积相似度
    VectorDB db(SimilarityMode::INNER_PRODUCT);

    // 插入500个随机向量
    const int num_vectors = 500;
    float vector[DIM];
    for (int i = 0; i < num_vectors; ++i) {
        generate_random_vector(vector);
        db.insert(vector, i);
    }

    std::cout << "Inserted " << db.size() << " vectors into VectorDB." << std::endl;

    // 执行100次Top-10查询
    const int num_queries = 100;
    const int k = 10;
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < num_queries; ++i) {
        generate_random_vector(vector);
        auto results = db.search_topk(vector, k);

        // 验证结果数量
        if (results.size() != std::min(k, num_vectors)) {
            std::cerr << "Search result size mismatch!" << std::endl;
            return 1;
        }

        // 验证结果排序
        for (size_t j = 1; j < results.size(); ++j) {
            if (results[j].score > results[j - 1].score) {
                std::cerr << "Search results are not sorted correctly!" << std::endl;
                return 1;
            }
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    double avg_duration = static_cast<double>(duration) / num_queries;

    std::cout << "Executed " << num_queries << " Top-" << k << " queries." << std::endl;
    std::cout << "Average query time: " << avg_duration << " microseconds." << std::endl;

    // 测试余弦相似度
    VectorDB db_cosine(SimilarityMode::COSINE);
    for (int i = 0; i < num_vectors; ++i) {
        generate_random_vector(vector);
        db_cosine.insert(vector, i);
    }

    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < num_queries; ++i) {
        generate_random_vector(vector);
        auto results = db_cosine.search_topk(vector, k);

        // 验证结果数量
        if (results.size() != std::min(k, num_vectors)) {
            std::cerr << "Cosine search result size mismatch!" << std::endl;
            return 1;
        }

        // 验证结果排序
        for (size_t j = 1; j < results.size(); ++j) {
            if (results[j].score > results[j - 1].score) {
                std::cerr << "Cosine search results are not sorted correctly!" << std::endl;
                return 1;
            }
        }
    }
    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    avg_duration = static_cast<double>(duration) / num_queries;

    std::cout << "\nCosine similarity mode:" << std::endl;
    std::cout << "Executed " << num_queries << " Top-" << k << " queries." << std::endl;
    std::cout << "Average query time: " << avg_duration << " microseconds." << std::endl;

    std::cout << "\nAll tests passed!" << std::endl;

    return 0;
}
