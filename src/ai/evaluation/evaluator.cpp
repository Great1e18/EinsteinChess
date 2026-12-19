#include "ai/evaluation/evaluator.h"

#include "core/rules.h"

#include <stdexcept>

namespace einstein {

double Evaluator::evaluate(const Board &board, Color nextPlayer) const {
    if (auto result = winner(board)) {
        return *result == Color::Red ? 1.0 : -1.0;
    }
    const double score = estimate(board, nextPlayer);
    if (!(score > -1.0 && score < 1.0)) {
        throw std::logic_error("Nonterminal evaluation must be strictly between -1 and 1");
    }
    return score;
}

} // namespace einstein
