#include "ai/search/mcts.h"
#include "ai/search/rollout.h"
#include "core/random.h"
#include "core/rules.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <stdexcept>

namespace einstein {
namespace {
struct Node;
struct Edge {
    Move move;
    int visits = 0;
    double wins = 0;
    // The next die is sampled, never selected by UCT.
    std::array<Node *, piecesPerSide> outcomes{};
};

struct Node {
    int visits = 0;
    std::vector<Edge> edges;
    explicit Node(const std::vector<Move> &moves) {
        edges.reserve(moves.size());
        for (auto move : moves)
            edges.push_back(Edge{move});
    }

    Edge &select(std::mt19937 &rng) {
        if (visits < static_cast<int>(edges.size())) {
            // Expand in random order without replacement.
            std::uniform_int_distribution<int> unvisited(visits,
                                                         static_cast<int>(edges.size()) - 1);
            std::swap(edges[visits], edges[unvisited(rng)]);
            return edges[visits];
        }
        const double exploration = 2 * std::log(visits);
        double best = -1;
        Edge *selected = nullptr;
        for (auto &edge : edges) {
            const double score = edge.wins / edge.visits + std::sqrt(exploration / edge.visits);
            if (score > best) {
                best = score;
                selected = &edge;
            }
        }
        return *selected;
    }
};

struct Tree {
    // deque keeps pointers stable as the tree grows. The tree owns all nodes.
    std::deque<Node> nodes;
    std::mt19937 &rng;
    const SearchLimits &limits;

    const Evaluator *evaluator;
    // Return red win probability at every level. Store local rewards on edges.
    std::optional<double> simulate(Node &node, const Board &board, Color turn, int die) {
        if (limits.expired())
            return std::nullopt;
        Edge &edge = node.select(rng);
        auto next = applyMove(board, turn, die, edge.move).value();
        std::optional<double> result;
        if (auto win = winner(next))
            result = double(*win == Color::Red);
        else {
            const auto opponent = turn == Color::Red ? Color::Blue : Color::Red;
            if (!edge.visits) {
                if (evaluator) {
                    if (limits.stats)
                        ++limits.stats->evaluations;
                    result = (1 + evaluator->evaluate(next, opponent)) / 2;
                } else if (auto win = randomRollout(next, opponent, rng, limits))
                    result = double(*win == Color::Red);
            } else {
                const int roll = rollDice(rng);
                auto &child = edge.outcomes[roll - 1];
                if (!child) {
                    // Bound storage per move. Keep sampling existing branches when full.
                    constexpr std::size_t maxNodes = 32768;
                    if (nodes.size() < maxNodes)
                        child = &nodes.emplace_back(legalMoves(next, opponent, roll));
                }
                if (child)
                    result = simulate(*child, next, opponent, roll);
                else if (evaluator) {
                    // Preserve the sampled roll without allocating another permanent node.
                    Node leaf(legalMoves(next, opponent, roll));
                    result = simulate(leaf, next, opponent, roll);
                } else if (auto win = randomRollout(next, opponent, rng, limits, roll))
                    result = double(*win == Color::Red);
            }
        }
        if (!result || limits.expired())
            return std::nullopt;
        // Local win rates make the opponent maximize its own chances too.
        ++node.visits;
        ++edge.visits;
        edge.wins += turn == Color::Red ? *result : 1 - *result;
        return result;
    }
};
} // namespace

std::optional<Move> mctsSearch(const State &state, int iterations, std::mt19937 &rng,
                               const SearchLimits &limits, const Evaluator *evaluator) {
    if (iterations < 1)
        throw std::invalid_argument("Expected positive iteration count");
    if (!state.dice)
        return std::nullopt;
    auto moves = legalMoves(state.board, state.turn, *state.dice);
    if (moves.empty())
        return std::nullopt;
    if (moves.size() == 1)
        return moves.front();
    for (auto move : moves)
        if (winner(applyMove(state.board, state.turn, *state.dice, move).value()))
            return move;
    Tree tree{{}, rng, limits, evaluator};
    auto &root = tree.nodes.emplace_back(moves);
    while (root.visits < iterations && tree.simulate(root, state.board, state.turn, *state.dice)) {
    }
    if (limits.stats) {
        limits.stats->nodes += tree.nodes.size();
        limits.stats->iterations += root.visits;
    }
    if (!root.visits)
        return moves.front();
    auto best =
        std::max_element(root.edges.begin(), root.edges.end(), [](const Edge &a, const Edge &b) {
            return a.visits == b.visits ? a.wins < b.wins : a.visits < b.visits;
        });
    return best->move;
}
} // namespace einstein
