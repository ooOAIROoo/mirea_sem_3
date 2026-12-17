#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct Result {
    int length;
    std::string subsequence;
    std::uint64_t states;
};

static Result solve(const std::string& s) {
    const std::size_t n = s.size();
    if (n == 0) return {0, "", 0};

    std::vector<std::vector<int>> dp(n, std::vector<int>(n));
    for (std::size_t i = 0; i < n; ++i) dp[i][i] = 1;

    for (std::size_t len = 2; len <= n; ++len) {
        for (std::size_t i = 0; i + len <= n; ++i) {
            const std::size_t j = i + len - 1;
            if (s[i] == s[j]) {
                dp[i][j] = 2 + ((len == 2) ? 0 : dp[i + 1][j - 1]);
            } else {
                dp[i][j] = std::max(dp[i + 1][j], dp[i][j - 1]);
            }
        }
    }

    std::string left, right;
    std::size_t i = 0, j = n - 1;
    while (i < j) {
        if (s[i] == s[j]) {
            left += s[i];
            right += s[j];
            ++i;
            --j;
        } else if (dp[i + 1][j] >= dp[i][j - 1]) {
            ++i;
        } else {
            --j;
        }
    }
    if (i == j) left += s[i];
    std::reverse(right.begin(), right.end());
    return {dp[0][n - 1], left + right,
            static_cast<std::uint64_t>(n) * (n + 1) / 2};
}

// Эталон для коротких строк: перебираются все 2^n подпоследовательностей.
static std::uint64_t brute(const std::string& s) {
    const std::size_t n = s.size();
    std::uint64_t best = 0;
    const std::uint64_t limit = std::uint64_t{1} << n;
    for (std::uint64_t mask = 0; mask < limit; ++mask) {
        std::string candidate;
        for (std::size_t k = 0; k < n; ++k) {
            if ((mask >> k) & 1U) candidate += s[k];
        }
        if (std::equal(candidate.begin(), candidate.end(), candidate.rbegin())) {
            best = std::max<std::uint64_t>(best, candidate.size());
        }
    }
    return best;
}

static volatile std::uint64_t benchmarkSink = 0;

template <typename Function>
static double averageMicroseconds(Function function, std::size_t repetitions) {
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < repetitions; ++i) {
        benchmarkSink = benchmarkSink + function();
    }
    const auto finish = std::chrono::steady_clock::now();
    const double totalMicroseconds =
        std::chrono::duration<double, std::micro>(finish - start).count();
    return totalMicroseconds / repetitions;
}

static void printTimingComparison(const std::string& s) {
    constexpr std::size_t dpRepetitions = 5000;
    constexpr std::size_t bruteRepetitions = 200;

    const double dpTime = averageMicroseconds(
        [&s] { return static_cast<std::uint64_t>(solve(s).length); },
        dpRepetitions);
    std::cout << std::fixed << std::setprecision(3)
              << "Среднее время динамического программирования: "
              << dpTime << " мкс (" << dpRepetitions << " запусков)\n";

    if (s.size() <= 12) {
        const double bruteTime = averageMicroseconds(
            [&s] { return brute(s); }, bruteRepetitions);
        std::cout << "Среднее время полного перебора: "
                  << bruteTime << " мкс (" << bruteRepetitions << " запусков)\n";
        if (dpTime > 0.0) {
            std::cout << "Ускорение ДП относительно перебора: "
                      << bruteTime / dpTime << " раз\n";
        }
    } else {
        std::cout << "Полный перебор по времени не запускается для n > 12: "
                  << "число подпоследовательностей растёт как 2^n.\n";
    }
}

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--self-test") {
        const std::vector<std::string> cases = {
            "", "A", "ABCD", "AAAA", "BBABCBCAB", "ABCDA"
        };
        for (const auto& s : cases) {
            const auto result = solve(s);
            if (s.size() <= 20 && brute(s) != static_cast<std::uint64_t>(result.length)) {
                std::cerr << "Ошибка самопроверки для строки: " << s << '\n';
                return 1;
            }
            if (static_cast<int>(result.subsequence.size()) != result.length ||
                !std::equal(result.subsequence.begin(), result.subsequence.end(),
                            result.subsequence.rbegin())) {
                std::cerr << "Некорректное восстановление подпоследовательности\n";
                return 2;
            }
        }
        std::cout << "Все проверки пройдены\n";
        return 0;
    }

    const std::string s = argc > 1 ? argv[1] : "BBABCBCAB";
    const auto result = solve(s);
    std::cout << "Исходная строка: " << s << '\n'
              << "Длина наибольшей палиндромной подпоследовательности: "
              << result.length << '\n'
              << "Одна из подпоследовательностей: " << result.subsequence << '\n'
              << "Состояний ДП: " << result.states << '\n'
              << "Оценка перебора в лоб: 2^n = ";
    if (s.size() < 63) std::cout << (std::uint64_t{1} << s.size());
    else std::cout << ">2^63";
    std::cout << " кандидатов\n";
    if (s.size() <= 20) {
        std::cout << "Проверка перебором: "
                  << (brute(s) == static_cast<std::uint64_t>(result.length)
                          ? "пройдена" : "ОШИБКА") << '\n';
    }
    printTimingComparison(s);
}
