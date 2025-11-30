#include "VectorDB.h"

VectorDB::VectorDB(SimilarityMode mode) : mode_(mode) {
}

void VectorDB::insert(const float* vector, int64_t id) {
    Vector v;
    std::copy(vector, vector + DIM, v.data);
    v.id = id;
    vectors_.push_back(v);

    if (mode_ == SimilarityMode::COSINE) {
        norms_.push_back(compute_norm(vector));
    }
}

std::vector<SearchResult> VectorDB::search_topk(const float* query, int k) const {
    if (vectors_.empty() || k <= 0) {
        return {};
    }

    int actual_k = std::min(k, static_cast<int>(vectors_.size()));
    std::vector<SearchResult> results;
    results.reserve(vectors_.size());

    float query_norm = 1.0f;
    if (mode_ == SimilarityMode::COSINE) {
        query_norm = compute_norm(query);
    }

    for (size_t i = 0; i < vectors_.size(); ++i) {
        const Vector& v = vectors_[i];

        // 预取下一个向量到缓存
        if (i + 1 < vectors_.size()) {
            __builtin_prefetch(&vectors_[i + 1], 0, 0);
        }

        float score = 0.0f;
        if (mode_ == SimilarityMode::INNER_PRODUCT) {
            score = inner_product(query, v.data);
        } else {
            score = cosine_similarity(query, v.data, norms_[i]) / (query_norm * norms_[i]);
        }

        results.push_back({v.id, score});
    }

    // 排序并取topk
    std::partial_sort(results.begin(), results.begin() + actual_k, results.end(), std::greater<SearchResult>());
    results.resize(actual_k);

    return results;
}

size_t VectorDB::size() const {
    return vectors_.size();
}

float VectorDB::inner_product(const float* a, const float* b) const {
    float sum = 0.0f;

    // 手动展开循环，每次处理4个元素
    const int steps = DIM / 4;
    for (int i = 0; i < steps; ++i) {
        sum += a[4 * i] * b[4 * i];
        sum += a[4 * i + 1] * b[4 * i + 1];
        sum += a[4 * i + 2] * b[4 * i + 2];
        sum += a[4 * i + 3] * b[4 * i + 3];
    }

    return sum;
}

float VectorDB::cosine_similarity(const float* a, const float* b, float b_norm) const {
    // 余弦相似度的分子就是内积
    return inner_product(a, b);
}

float VectorDB::compute_norm(const float* a) const {
    float sum = 0.0f;

    // 手动展开循环，每次处理4个元素
    const int steps = DIM / 4;
    for (int i = 0; i < steps; ++i) {
        float val0 = a[4 * i];
        float val1 = a[4 * i + 1];
        float val2 = a[4 * i + 2];
        float val3 = a[4 * i + 3];

        sum += val0 * val0;
        sum += val1 * val1;
        sum += val2 * val2;
        sum += val3 * val3;
    }

    return std::sqrt(sum);
}
