#include "arena/arena.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace einstein;
using namespace einstein::arena;

void usage() {
    std::cout
        << "einstein-arena --a NAME --b NAME [--pairs 1000] [--progress] [--resume-from N] "
           "[--seed 42] [--csv FILE] "
           "[--time-ms N [--reserve-ms N]]\nTimed strategies: emm:material mc mcts\nStrategies:";
    for (const auto &strategy : strategies())
        std::cout << ' ' << strategy.name;
    std::cout << '\n';
}

std::uint32_t number(const std::string &value) {
    std::uint32_t result;
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::invalid_argument("Expected unsigned 32-bit integer: " + value);
    return result;
}

const char *reason(WinReason value) {
    switch (value) {
    case WinReason::Corner:
        return "corner";
    case WinReason::Elimination:
        return "elimination";
    case WinReason::Timeout:
        return "timeout";
    case WinReason::Both:
        return "both";
    }
    throw std::logic_error("Unknown win reason");
}

std::string encode(const Layout &layout) {
    std::string result;
    for (int n : layout)
        result += std::to_string(n);
    return result;
}

void writePair(std::ostream &out, const PairResult &pair, std::uint32_t seed, const std::string &a,
               const std::string &b, TimeControl time) {
    auto row = [&](GameResult game, bool swapped) {
        const bool redWon = game.winner == Color::Red;
        out << seed << ',' << pair.id << ',' << a << ',' << b << ',' << (swapped ? "blue" : "red")
            << ',' << (swapped ? b : a) << ',' << (swapped ? a : b) << ','
            << (redWon ? "red" : "blue") << ',' << (redWon != swapped ? "A" : "B") << ','
            << game.plies << ',' << reason(game.reason) << ',' << encode(pair.red) << ','
            << encode(pair.blue) << ',' << pair.diceSeed << ',' << pair.seedA << ',' << pair.seedB
            << ',' << time.limit.count() << ',' << time.reserve.count() << ',' << game.red.calls
            << ',' << game.red.total.count() << ',' << game.red.longest.count() << ','
            << game.blue.calls << ',' << game.blue.total.count() << ',' << game.blue.longest.count()
            << '\n';
    };
    row(pair.aRed, false);
    row(pair.aBlue, true);
}

void report(const Statistics &s, double seconds) {
    auto timing = [](char label, Timing t, std::uint64_t losses) {
        std::cout << label << " mean/max ms: " << (t.calls ? t.total.count() / 1e6 / t.calls : 0)
                  << "/" << t.longest.count() / 1e6 << " timeouts: " << losses << '\n';
    };
    timing('A', s.aTime, s.aTimeouts);
    timing('B', s.bTime, s.bTimeouts);
    const double n = s.pairs();
    const double rate = s.winRate();
    const auto wins = s.winsAsRed + s.winsAsBlue;
    std::cout << std::fixed << std::setprecision(2) << "Games: " << 2 * s.pairs()
              << "   A wins: " << wins << "   B wins: " << 2 * s.pairs() - wins
              << "\n           Total    As red   As blue\n";
    auto rates = [](char player, double total, double red, double blue) {
        std::cout << player << "       " << std::setw(7) << total * 100 << "% " << std::setw(7)
                  << red * 100 << "% " << std::setw(7) << blue * 100 << "%\n";
    };
    rates('A', rate, s.winsAsRed / n, s.winsAsBlue / n);
    rates('B', 1 - rate, 1 - s.winsAsBlue / n, 1 - s.winsAsRed / n);
    std::cout << "A paired 95% CI (approx.): ";
    const auto se = s.standardError();
    if (n >= 30 && se && *se > 0) {
        std::cout << std::max(0.0, rate - 1.96 * (*se)) * 100 << "% - "
                  << std::min(1.0, rate + 1.96 * (*se)) * 100 << "%\n";
    } else {
        std::cout << "N/A (under 30 pairs or zero sample variance)\n";
    }
    std::cout << "Red win rate: " << 50 * (s.winsAsRed + n - s.winsAsBlue) / n << "%\n"
              << "Plies (avg/min/max): " << s.totalPlies / (2 * n) << '/' << s.minPlies << '/'
              << s.maxPlies << "\nCorner: " << s.corner << "   Elimination: " << s.elimination
              << "   Both: " << s.both << "\nElapsed: " << std::setprecision(6) << seconds << " s";
    if (seconds > 0)
        std::cout << "   Games/s: " << std::setprecision(2) << 2 * n / seconds;
    std::cout << '\n';
}

int run(int argc, char **argv) {
    if (argc == 1) {
        usage();
        return 0;
    }
    Config config;
    bool progress = false;
    std::optional<std::uint32_t> reserve;
    std::string nameA, nameB, path;
    for (int i = 1; i < argc; ++i) {
        const std::string key = argv[i];
        if (key == "--help" || key == "--list") {
            usage();
            return 0;
        }
        if (key == "--progress") {
            progress = true;
            continue;
        }
        if (++i == argc)
            throw std::invalid_argument("Missing value for " + key);
        const std::string value = argv[i];
        if (key == "--a")
            nameA = value;
        else if (key == "--b")
            nameB = value;
        else if (key == "--time-ms") {
            config.time.limit = std::chrono::milliseconds(number(value));
            if (!config.time.limit.count())
                throw std::invalid_argument("Expected positive time limit");
        } else if (key == "--reserve-ms")
            reserve = number(value);
        else if (key == "--resume-from")
            config.firstPair = number(value);
        else if (key == "--pairs")
            config.pairs = number(value);
        else if (key == "--seed")
            config.seed = number(value);
        else if (key == "--csv" && !value.empty())
            path = value;
        else
            throw std::invalid_argument("Invalid option: " + key);
    }
    if (nameA.empty() || nameB.empty() || config.firstPair >= config.pairs)
        throw std::invalid_argument("Specify --a and --b and a positive pair count");
    const bool timed = config.time.limit.count() > 0;
    if (reserve && *reserve >= config.time.limit.count())
        throw std::invalid_argument("Reserve must be below --time-ms");
    config.time.reserve =
        reserve ? std::chrono::milliseconds(*reserve)
                : std::chrono::duration_cast<std::chrono::microseconds>(config.time.limit) / 20;
    const auto a = strategyNamed(nameA, timed);
    const auto &b = strategyNamed(nameB, timed);
    std::ofstream csv;
    const auto start = std::chrono::steady_clock::now();
    PairSink sink;
    if (!path.empty()) {
        if (!config.firstPair && std::filesystem::exists(path))
            throw std::runtime_error("File already exists: " + path);
        if (config.firstPair && !std::filesystem::exists(path))
            throw std::runtime_error("Missing resume file");
        csv.open(path, config.firstPair ? std::ios::app : std::ios::out);
        if (!csv)
            throw std::runtime_error("Cannot open " + path);
        csv.exceptions(std::ios::failbit | std::ios::badbit);
        if (!config.firstPair)
            csv << "seed,pair_id,a,b,a_color,red,blue,winner_color,winner_slot,plies,reason,red_"
                   "layout,"
                   "blue_layout,dice_seed,a_seed,b_seed,time_ms,reserve_us,red_calls,red_ns,red_"
                   "max_ns,"
                   "blue_calls,blue_ns,blue_max_ns\n";
        csv.flush();
    }
    if (progress || csv.is_open()) {
        sink = [&](const PairResult &pair) {
            if (csv.is_open()) {
                writePair(csv, pair, config.seed, nameA, nameB, config.time);
                csv.flush();
            }
            if (progress) {
                const auto done = pair.id + 1;
                const double seconds =
                    std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                std::cerr << nameA << " vs " << nameB << "  " << done << "/" << config.pairs
                          << " pairs, ETA " << std::fixed << std::setprecision(0)
                          << seconds * (config.pairs - done) / (done - config.firstPair) << " s\n";
            }
        };
    }
    std::cout << "A: " << nameA << "   B: " << nameB << "   Pairs: " << config.pairs
              << "   Seed: " << config.seed << '\n';
    const auto stats = runMatchup(a, b, config, sink);
    if (csv.is_open())
        csv.close();
    report(stats, std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
    return 0;
}
} // namespace

int main(int argc, char **argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception &error) {
        std::cerr << "Arena: " << error.what() << '\n';
        return 1;
    }
}
