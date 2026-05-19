#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <iostream>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

using int64 = long long;

class FastScanner {
public:
    template <typename T>
    bool next(T& out) {
        int c = get_char();
        while (c != EOF && c <= ' ') {
            c = get_char();
        }
        if (c == EOF) {
            return false;
        }

        T sign = 1;
        if (c == '-') {
            sign = -1;
            c = get_char();
        }

        T value = 0;
        while (c >= '0' && c <= '9') {
            value = value * 10 + static_cast<T>(c - '0');
            c = get_char();
        }

        out = value * sign;
        return true;
    }

private:
    static constexpr std::size_t kBufferSize = 1 << 20;
    char buffer_[kBufferSize];
    std::size_t index_ = 0;
    std::size_t size_ = 0;

    int get_char() {
        if (index_ >= size_) {
            size_ = std::fread(buffer_, 1, kBufferSize, stdin);
            index_ = 0;
            if (size_ == 0) {
                return EOF;
            }
        }
        return buffer_[index_++];
    }
};

struct Graph {
    int n = 0;
    std::vector<int64> weight;
    std::vector<int> degree;
    std::vector<int64> neighbor_weight_sum;
    std::vector<int> offset;
    std::vector<int> adj;
};

struct Solution {
    int64 total_weight = 0;
    std::vector<int> vertices;
};

class Solver {
public:
    explicit Solver(const Graph& graph)
        : graph_(graph), chosen_(graph.n, 0), local_index_(graph.n, -1) {}

    Solution solve() {
        std::vector<char> seen(graph_.n, 0);
        std::deque<int> queue;

        for (int start = 0; start < graph_.n; ++start) {
            if (seen[start]) {
                continue;
            }

            std::vector<int> component;
            component.reserve(64);
            int64 degree_sum = 0;

            seen[start] = 1;
            queue.push_back(start);

            while (!queue.empty()) {
                const int v = queue.front();
                queue.pop_front();
                component.push_back(v);
                degree_sum += graph_.degree[v];

                for (int edge = graph_.offset[v]; edge < graph_.offset[v + 1]; ++edge) {
                    const int to = graph_.adj[edge];
                    if (!seen[to]) {
                        seen[to] = 1;
                        queue.push_back(to);
                    }
                }
            }

            const int64 edge_count = degree_sum / 2;
            for (const int v : solve_component(component, edge_count)) {
                chosen_[v] = 1;
            }
        }

        Solution solution;
        solution.vertices.reserve(graph_.n);
        for (int v = 0; v < graph_.n; ++v) {
            if (chosen_[v]) {
                solution.total_weight += graph_.weight[v];
                solution.vertices.push_back(v + 1);
            }
        }

        validate_solution(solution.total_weight);
        return solution;
    }

private:
    struct LocalComponent {
        std::vector<int64> weight;
        std::vector<int> degree;
        std::vector<int64> neighbor_weight_sum;
        std::vector<int> offset;
        std::vector<int> adj;
        std::vector<int> augment_order;
    };

    struct HeapEntry {
        long double score = 0.0L;
        int64 weight = 0;
        int degree = 0;
        int vertex = -1;
        int version = 0;

        bool operator<(const HeapEntry& other) const {
            if (score != other.score) {
                return score < other.score;
            }
            if (weight != other.weight) {
                return weight < other.weight;
            }
            if (degree != other.degree) {
                return degree > other.degree;
            }
            return vertex > other.vertex;
        }
    };

    static constexpr int kExactMeetInMiddleLimit = 40;

    const Graph& graph_;
    std::vector<char> chosen_;
    std::vector<int> local_index_;

    std::vector<int> solve_component(const std::vector<int>& component, int64 edge_count) {
        if (component.empty()) {
            return {};
        }
        if (edge_count == 0) {
            return component;
        }
        if (edge_count == static_cast<int64>(component.size()) - 1) {
            return solve_tree_component(component);
        }
        if (static_cast<int>(component.size()) <= kExactMeetInMiddleLimit) {
            return solve_small_component_exact(component);
        }
        return solve_large_component_heuristic(component);
    }

    void set_local_index(const std::vector<int>& component) {
        for (int i = 0; i < static_cast<int>(component.size()); ++i) {
            local_index_[component[i]] = i;
        }
    }

    void clear_local_index(const std::vector<int>& component) {
        for (const int v : component) {
            local_index_[v] = -1;
        }
    }

    std::vector<int> solve_tree_component(const std::vector<int>& component) {
        set_local_index(component);
        const int size = static_cast<int>(component.size());

        std::vector<int> parent(size, -1);
        std::vector<int> order;
        order.reserve(size);
        std::vector<int> stack = {0};
        parent[0] = -2;

        while (!stack.empty()) {
            const int local_v = stack.back();
            stack.pop_back();
            order.push_back(local_v);

            const int global_v = component[local_v];
            for (int edge = graph_.offset[global_v]; edge < graph_.offset[global_v + 1]; ++edge) {
                const int local_to = local_index_[graph_.adj[edge]];
                if (local_to == parent[local_v]) {
                    continue;
                }
                if (parent[local_to] != -1) {
                    continue;
                }
                parent[local_to] = local_v;
                stack.push_back(local_to);
            }
        }

        std::vector<int64> take(size, 0);
        std::vector<int64> skip(size, 0);

        for (int idx = size - 1; idx >= 0; --idx) {
            const int local_v = order[idx];
            take[local_v] = graph_.weight[component[local_v]];
            skip[local_v] = 0;

            const int global_v = component[local_v];
            for (int edge = graph_.offset[global_v]; edge < graph_.offset[global_v + 1]; ++edge) {
                const int local_to = local_index_[graph_.adj[edge]];
                if (parent[local_to] != local_v) {
                    continue;
                }
                take[local_v] += skip[local_to];
                skip[local_v] += std::max(skip[local_to], take[local_to]);
            }
        }

        std::vector<int> selected;
        selected.reserve(size);
        std::vector<std::pair<int, bool>> rebuild = {{0, false}};

        while (!rebuild.empty()) {
            const auto [local_v, parent_taken] = rebuild.back();
            rebuild.pop_back();

            const bool choose_v = !parent_taken && take[local_v] >= skip[local_v];
            if (choose_v) {
                selected.push_back(component[local_v]);
            }

            const int global_v = component[local_v];
            for (int edge = graph_.offset[global_v]; edge < graph_.offset[global_v + 1]; ++edge) {
                const int local_to = local_index_[graph_.adj[edge]];
                if (parent[local_to] == local_v) {
                    rebuild.push_back({local_to, choose_v});
                }
            }
        }

        clear_local_index(component);
        return selected;
    }

    std::vector<int> solve_small_component_exact(const std::vector<int>& component) {
        set_local_index(component);
        const int total = static_cast<int>(component.size());
        const int left_size = total / 2;
        const int right_size = total - left_size;

        const std::uint32_t left_mask_limit = 1u << left_size;
        const std::uint32_t right_mask_limit = 1u << right_size;

        std::vector<std::uint32_t> left_adj(left_size, 0);
        std::vector<std::uint32_t> right_adj(right_size, 0);
        std::vector<std::uint32_t> cross_adj(left_size, 0);

        for (int local_v = 0; local_v < total; ++local_v) {
            const int global_v = component[local_v];
            for (int edge = graph_.offset[global_v]; edge < graph_.offset[global_v + 1]; ++edge) {
                const int local_to = local_index_[graph_.adj[edge]];
                if (local_to <= local_v) {
                    continue;
                }

                if (local_v < left_size && local_to < left_size) {
                    left_adj[local_v] |= 1u << local_to;
                    left_adj[local_to] |= 1u << local_v;
                } else if (local_v >= left_size && local_to >= left_size) {
                    const int rv = local_v - left_size;
                    const int ru = local_to - left_size;
                    right_adj[rv] |= 1u << ru;
                    right_adj[ru] |= 1u << rv;
                } else {
                    const int lv = local_v < left_size ? local_v : local_to;
                    const int rv = local_v < left_size ? local_to - left_size : local_v - left_size;
                    cross_adj[lv] |= 1u << rv;
                }
            }
        }

        std::vector<char> right_independent(right_mask_limit, 0);
        std::vector<int64> right_weight(right_mask_limit, 0);
        std::vector<int64> best_right_weight(right_mask_limit, 0);
        std::vector<std::uint32_t> best_right_subset(right_mask_limit, 0);

        right_independent[0] = 1;
        for (std::uint32_t mask = 1; mask < right_mask_limit; ++mask) {
            const std::uint32_t bit = mask & (~mask + 1u);
            const int idx = __builtin_ctz(mask);
            const std::uint32_t previous = mask ^ bit;

            if (right_independent[previous] && (right_adj[idx] & previous) == 0) {
                right_independent[mask] = 1;
                right_weight[mask] = right_weight[previous] + graph_.weight[component[left_size + idx]];
                best_right_weight[mask] = right_weight[mask];
                best_right_subset[mask] = mask;
            }
        }

        for (int bit = 0; bit < right_size; ++bit) {
            for (std::uint32_t mask = 0; mask < right_mask_limit; ++mask) {
                if ((mask & (1u << bit)) == 0) {
                    continue;
                }
                const std::uint32_t previous = mask ^ (1u << bit);
                if (best_right_weight[previous] > best_right_weight[mask]) {
                    best_right_weight[mask] = best_right_weight[previous];
                    best_right_subset[mask] = best_right_subset[previous];
                }
            }
        }

        std::vector<char> left_independent(left_mask_limit, 0);
        std::vector<int64> left_weight(left_mask_limit, 0);
        std::vector<std::uint32_t> left_forbidden_right(left_mask_limit, 0);
        left_independent[0] = 1;

        int64 best_total_weight = best_right_weight[right_mask_limit - 1];
        std::uint32_t best_left_mask = 0;
        std::uint32_t best_right_mask = best_right_subset[right_mask_limit - 1];

        for (std::uint32_t mask = 1; mask < left_mask_limit; ++mask) {
            const std::uint32_t bit = mask & (~mask + 1u);
            const int idx = __builtin_ctz(mask);
            const std::uint32_t previous = mask ^ bit;

            if (!left_independent[previous] || (left_adj[idx] & previous) != 0) {
                continue;
            }

            left_independent[mask] = 1;
            left_weight[mask] = left_weight[previous] + graph_.weight[component[idx]];
            left_forbidden_right[mask] = left_forbidden_right[previous] | cross_adj[idx];

            const std::uint32_t allowed_right = (right_mask_limit - 1u) & ~left_forbidden_right[mask];
            const int64 candidate_weight = left_weight[mask] + best_right_weight[allowed_right];
            if (candidate_weight > best_total_weight) {
                best_total_weight = candidate_weight;
                best_left_mask = mask;
                best_right_mask = best_right_subset[allowed_right];
            }
        }

        std::vector<int> selected;
        selected.reserve(total);
        for (int bit = 0; bit < left_size; ++bit) {
            if (best_left_mask & (1u << bit)) {
                selected.push_back(component[bit]);
            }
        }
        for (int bit = 0; bit < right_size; ++bit) {
            if (best_right_mask & (1u << bit)) {
                selected.push_back(component[left_size + bit]);
            }
        }

        clear_local_index(component);
        return selected;
    }

    static std::uint64_t splitmix64(std::uint64_t value) {
        value += 0x9e3779b97f4a7c15ULL;
        value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
        value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
        return value ^ (value >> 31U);
    }

    static long double random_factor(std::uint64_t seed, int vertex_id) {
        if (seed == 0) {
            return 1.0L;
        }
        const std::uint64_t mixed = splitmix64(seed ^ static_cast<std::uint64_t>(vertex_id + 1));
        const long double normalized = static_cast<long double>(mixed % 2001ULL) / 1000.0L;
        return 0.90L + normalized * 0.10L;
    }

    static long double score_vertex(
        int64 weight,
        int degree,
        int64 neighbor_weight_sum,
        int strategy,
        long double perturbation
    ) {
        const long double w = static_cast<long double>(weight);
        const long double d = static_cast<long double>(degree);
        const long double neighbor_mass = static_cast<long double>(neighbor_weight_sum);
        long double score = 0.0L;

        switch (strategy) {
            case 0:
                score = w / std::sqrt(d + 1.0L);
                break;
            case 1:
                score = w / (d + 1.0L);
                break;
            case 2:
                score = (w * w) / (neighbor_mass + w);
                break;
            default:
                score = w / std::sqrt(d + 1.0L) + 0.35L * ((w * w) / (neighbor_mass + w));
                break;
        }

        return score * perturbation;
    }

    LocalComponent build_local_component(const std::vector<int>& component) {
        LocalComponent local;
        const int size = static_cast<int>(component.size());
        local.weight.resize(size);
        local.degree.resize(size);
        local.neighbor_weight_sum.resize(size);
        local.offset.resize(size + 1, 0);

        for (int i = 0; i < size; ++i) {
            const int global_v = component[i];
            local.weight[i] = graph_.weight[global_v];
            local.degree[i] = graph_.degree[global_v];
            local.neighbor_weight_sum[i] = graph_.neighbor_weight_sum[global_v];
            local.offset[i + 1] = local.offset[i] + local.degree[i];
        }

        local.adj.resize(local.offset.back());
        std::vector<int> cursor = local.offset;
        for (int i = 0; i < size; ++i) {
            const int global_v = component[i];
            for (int edge = graph_.offset[global_v]; edge < graph_.offset[global_v + 1]; ++edge) {
                local.adj[cursor[i]++] = local_index_[graph_.adj[edge]];
            }
        }

        local.augment_order.resize(size);
        std::iota(local.augment_order.begin(), local.augment_order.end(), 0);
        std::sort(local.augment_order.begin(), local.augment_order.end(), [&](int lhs, int rhs) {
            if (local.weight[lhs] != local.weight[rhs]) {
                return local.weight[lhs] > local.weight[rhs];
            }
            if (local.degree[lhs] != local.degree[rhs]) {
                return local.degree[lhs] < local.degree[rhs];
            }
            return lhs < rhs;
        });

        return local;
    }

    std::vector<char> run_dynamic_greedy_pass(
        const LocalComponent& local,
        int strategy,
        std::uint64_t seed
    ) const {
        const int size = static_cast<int>(local.weight.size());
        std::vector<char> active(size, 1);
        std::vector<char> selected(size, 0);
        std::vector<int> active_degree = local.degree;
        std::vector<int64> active_neighbor_weight = local.neighbor_weight_sum;
        std::vector<int> version(size, 0);
        std::priority_queue<HeapEntry> heap;
        heap = std::priority_queue<HeapEntry>();

        auto push_vertex = [&](int vertex) {
            heap.push(HeapEntry{
                score_vertex(
                    local.weight[vertex],
                    active_degree[vertex],
                    active_neighbor_weight[vertex],
                    strategy,
                    random_factor(seed, vertex)
                ),
                local.weight[vertex],
                active_degree[vertex],
                vertex,
                version[vertex]
            });
        };

        for (int v = 0; v < size; ++v) {
            push_vertex(v);
        }

        int remaining_active = size;
        while (remaining_active > 0) {
            HeapEntry current;
            do {
                current = heap.top();
                heap.pop();
            } while (!active[current.vertex] || current.version != version[current.vertex]);

            const int chosen = current.vertex;
            selected[chosen] = 1;

            std::vector<int> removed;
            removed.reserve(local.degree[chosen] + 1);
            auto deactivate = [&](int vertex) {
                if (!active[vertex]) {
                    return;
                }
                active[vertex] = 0;
                --remaining_active;
                removed.push_back(vertex);
            };

            deactivate(chosen);
            for (int edge = local.offset[chosen]; edge < local.offset[chosen + 1]; ++edge) {
                deactivate(local.adj[edge]);
            }

            for (const int removed_vertex : removed) {
                for (int edge = local.offset[removed_vertex]; edge < local.offset[removed_vertex + 1]; ++edge) {
                    const int to = local.adj[edge];
                    if (!active[to]) {
                        continue;
                    }
                    --active_degree[to];
                    active_neighbor_weight[to] -= local.weight[removed_vertex];
                    ++version[to];
                    push_vertex(to);
                }
            }
        }

        return selected;
    }

    int64 improve_solution_locally(const LocalComponent& local, std::vector<char>& selected) const {
        const int size = static_cast<int>(local.weight.size());
        std::vector<int> selected_conflicts(size, 0);
        std::vector<int> unique_conflict(size, -1);
        std::vector<int> mark(size, -1);
        int mark_stamp = 0;
        int64 total_weight = 0;

        for (int v = 0; v < size; ++v) {
            if (selected[v]) {
                total_weight += local.weight[v];
            }
        }

        auto locate_unique_conflict = [&](int vertex) {
            for (int edge = local.offset[vertex]; edge < local.offset[vertex + 1]; ++edge) {
                const int to = local.adj[edge];
                if (selected[to]) {
                    return to;
                }
            }
            return -1;
        };

        auto add_vertex = [&](int vertex) {
            selected[vertex] = 1;
            total_weight += local.weight[vertex];
            for (int edge = local.offset[vertex]; edge < local.offset[vertex + 1]; ++edge) {
                const int to = local.adj[edge];
                if (selected_conflicts[to] == 0) {
                    unique_conflict[to] = vertex;
                } else if (selected_conflicts[to] == 1) {
                    unique_conflict[to] = -2;
                }
                ++selected_conflicts[to];
            }
        };

        auto remove_vertex = [&](int vertex) {
            selected[vertex] = 0;
            total_weight -= local.weight[vertex];
            for (int edge = local.offset[vertex]; edge < local.offset[vertex + 1]; ++edge) {
                const int to = local.adj[edge];
                --selected_conflicts[to];
                if (selected_conflicts[to] == 0) {
                    unique_conflict[to] = -1;
                } else if (selected_conflicts[to] == 1) {
                    unique_conflict[to] = locate_unique_conflict(to);
                } else {
                    unique_conflict[to] = -2;
                }
            }
        };

        for (int vertex = 0; vertex < size; ++vertex) {
            if (!selected[vertex]) {
                continue;
            }
            for (int edge = local.offset[vertex]; edge < local.offset[vertex + 1]; ++edge) {
                const int to = local.adj[edge];
                if (selected_conflicts[to] == 0) {
                    unique_conflict[to] = vertex;
                } else if (selected_conflicts[to] == 1) {
                    unique_conflict[to] = -2;
                }
                ++selected_conflicts[to];
            }
        }

        auto augment_greedily = [&]() {
            for (const int vertex : local.augment_order) {
                if (!selected[vertex] && selected_conflicts[vertex] == 0) {
                    add_vertex(vertex);
                }
            }
        };

        augment_greedily();

        const int max_rounds = size > 50000 ? 4 : 8;
        const int pair_limit = size > 75000 ? 24 : 40;

        for (int round = 0; round < max_rounds; ++round) {
            int64 best_gain = 0;
            int best_add = -1;
            int best_remove = -1;

            for (int vertex = 0; vertex < size; ++vertex) {
                if (selected[vertex] || selected_conflicts[vertex] != 1) {
                    continue;
                }
                const int blocked_by = unique_conflict[vertex];
                if (blocked_by < 0) {
                    continue;
                }
                const int64 gain = local.weight[vertex] - local.weight[blocked_by];
                if (gain > best_gain) {
                    best_gain = gain;
                    best_add = vertex;
                    best_remove = blocked_by;
                }
            }

            if (best_gain > 0) {
                remove_vertex(best_remove);
                add_vertex(best_add);
                augment_greedily();
                continue;
            }

            int64 best_pair_gain = 0;
            int swap_out = -1;
            int first_in = -1;
            int second_in = -1;

            for (int selected_vertex = 0; selected_vertex < size; ++selected_vertex) {
                if (!selected[selected_vertex]) {
                    continue;
                }

                std::vector<int> candidates;
                candidates.reserve(local.degree[selected_vertex]);
                for (int edge = local.offset[selected_vertex]; edge < local.offset[selected_vertex + 1]; ++edge) {
                    const int candidate = local.adj[edge];
                    if (!selected[candidate] &&
                        selected_conflicts[candidate] == 1 &&
                        unique_conflict[candidate] == selected_vertex) {
                        candidates.push_back(candidate);
                    }
                }

                if (candidates.size() < 2) {
                    continue;
                }

                std::sort(candidates.begin(), candidates.end(), [&](int lhs, int rhs) {
                    if (local.weight[lhs] != local.weight[rhs]) {
                        return local.weight[lhs] > local.weight[rhs];
                    }
                    return lhs < rhs;
                });
                if (static_cast<int>(candidates.size()) > pair_limit) {
                    candidates.resize(pair_limit);
                }

                for (int i = 0; i < static_cast<int>(candidates.size()); ++i) {
                    ++mark_stamp;
                    const int a = candidates[i];
                    for (int edge = local.offset[a]; edge < local.offset[a + 1]; ++edge) {
                        mark[local.adj[edge]] = mark_stamp;
                    }

                    for (int j = i + 1; j < static_cast<int>(candidates.size()); ++j) {
                        const int b = candidates[j];
                        if (mark[b] == mark_stamp) {
                            continue;
                        }
                        const int64 gain = local.weight[a] + local.weight[b] - local.weight[selected_vertex];
                        if (gain > best_pair_gain) {
                            best_pair_gain = gain;
                            swap_out = selected_vertex;
                            first_in = a;
                            second_in = b;
                        }
                    }
                }
            }

            if (best_pair_gain > 0) {
                remove_vertex(swap_out);
                add_vertex(first_in);
                add_vertex(second_in);
                augment_greedily();
                continue;
            }

            break;
        }

        return total_weight;
    }

    std::vector<int> solve_large_component_heuristic(const std::vector<int>& component) {
        set_local_index(component);
        const LocalComponent local = build_local_component(component);
        const int size = static_cast<int>(component.size());

        std::vector<std::pair<int, std::uint64_t>> passes = {
            {0, 0ULL},
            {1, 0ULL},
            {2, 0ULL},
            {3, 0ULL},
            {0, 0x9e3779b97f4a7c15ULL},
            {1, 0xbf58476d1ce4e5b9ULL},
        };

        if (size > 80000) {
            passes.resize(3);
        } else if (size > 30000) {
            passes.resize(4);
        }

        int64 best_weight = -1;
        std::vector<char> best_selected;

        for (const auto& [strategy, seed] : passes) {
            std::vector<char> selected = run_dynamic_greedy_pass(local, strategy, seed);
            const int64 candidate_weight = improve_solution_locally(local, selected);
            if (candidate_weight > best_weight) {
                best_weight = candidate_weight;
                best_selected = std::move(selected);
            }
        }

        if (best_selected.empty()) {
            best_selected.assign(size, 0);
            int best_vertex = 0;
            for (int i = 1; i < size; ++i) {
                if (local.weight[i] > local.weight[best_vertex]) {
                    best_vertex = i;
                }
            }
            best_selected[best_vertex] = 1;
        }

        std::vector<int> selected_vertices;
        for (int i = 0; i < size; ++i) {
            if (best_selected[i]) {
                selected_vertices.push_back(component[i]);
            }
        }

        clear_local_index(component);
        return selected_vertices;
    }

    void validate_solution(int64 expected_weight) const {
        int64 actual_weight = 0;
        for (int v = 0; v < graph_.n; ++v) {
            if (chosen_[v]) {
                actual_weight += graph_.weight[v];
            }
        }

        if (actual_weight != expected_weight) {
            throw std::runtime_error("Computed weight does not match the chosen set.");
        }

        for (int v = 0; v < graph_.n; ++v) {
            if (!chosen_[v]) {
                continue;
            }
            for (int edge = graph_.offset[v]; edge < graph_.offset[v + 1]; ++edge) {
                const int to = graph_.adj[edge];
                if (v < to && chosen_[to]) {
                    throw std::runtime_error("Output set is not conflict-free.");
                }
            }
        }
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    FastScanner scanner;
    int n = 0;
    long long edge_count_input = 0;
    if (!scanner.next(n) || !scanner.next(edge_count_input)) {
        return 0;
    }

    if (n < 0 || edge_count_input < 0) {
        throw std::runtime_error("Input contains a negative size.");
    }

    const std::size_t edge_count = static_cast<std::size_t>(edge_count_input);
    Graph graph;
    graph.n = n;
    graph.weight.resize(n);
    graph.degree.assign(n, 0);
    graph.neighbor_weight_sum.assign(n, 0);

    for (int i = 0; i < n; ++i) {
        scanner.next(graph.weight[i]);
    }

    std::vector<int> edge_u(edge_count);
    std::vector<int> edge_v(edge_count);
    for (std::size_t i = 0; i < edge_count; ++i) {
        int u = 0;
        int v = 0;
        scanner.next(u);
        scanner.next(v);
        --u;
        --v;
        edge_u[i] = u;
        edge_v[i] = v;
        ++graph.degree[u];
        ++graph.degree[v];
        graph.neighbor_weight_sum[u] += graph.weight[v];
        graph.neighbor_weight_sum[v] += graph.weight[u];
    }

    graph.offset.resize(n + 1, 0);
    for (int i = 0; i < n; ++i) {
        graph.offset[i + 1] = graph.offset[i] + graph.degree[i];
    }

    graph.adj.resize(graph.offset[n]);
    std::vector<int> cursor = graph.offset;
    for (std::size_t i = 0; i < edge_count; ++i) {
        const int u = edge_u[i];
        const int v = edge_v[i];
        graph.adj[cursor[u]++] = v;
        graph.adj[cursor[v]++] = u;
    }

    edge_u.clear();
    edge_v.clear();
    edge_u.shrink_to_fit();
    edge_v.shrink_to_fit();

    const Solution solution = Solver(graph).solve();
    std::cout << solution.total_weight << '\n';
    for (std::size_t i = 0; i < solution.vertices.size(); ++i) {
        if (i > 0) {
            std::cout << ' ';
        }
        std::cout << solution.vertices[i];
    }
    std::cout << '\n';

    return 0;
}
