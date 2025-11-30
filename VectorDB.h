#ifndef VECTORDB_H
#define VECTORDB_H

#include <vector>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <array>

// 向量维度
constexpr int DIM = 128;

// 相似度模式
enum class SimilarityMode {
    INNER_PRODUCT,
    COSINE
};

// 向量结构体，确保内存对齐
alignas(16) struct Vector {
    float data[DIM];
    int64_t id;
};

// 搜索结果结构体
struct SearchResult {
    int64_t id;
    float score;

    // 用于排序，内积和余弦相似度都是越大越相似
    bool operator<(const SearchResult& other) const {
        return score < other.score;
    }

    bool operator>(const SearchResult& other) const {
        return score > other.score;
    }
};

class VectorDB {
public:
    VectorDB(SimilarityMode mode = SimilarityMode::INNER_PRODUCT);
    ~VectorDB() = default;

    // 插入向量
    void insert(const float* vector, int64_t id);

    // 搜索topk相似向量
    std::vector<SearchResult> search_topk(const float* query, int k) const;

    // 获取向量数量
    size_t size() const;

private:
    SimilarityMode mode_;
    std::vector<Vector> vectors_;
    std::vector<float> norms_; // 存储每个向量的模长，用于余弦相似度计算

    // 计算内积
    float inner_product(const float* a, const float* b) const;

    // 计算余弦相似度
    float cosine_similarity(const float* a, const float* b, float b_norm) const;

    // 计算向量模长
    float compute_norm(const float* a) const;
};

#endif // VECTORDB_H
