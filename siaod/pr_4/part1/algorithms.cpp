#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// Вариант 3: строка для Шеннона—Фано, LZ77 и LZ78.
const std::string kShannonFanoText =
    "Эне-бене, рики-таки, Буль-буль-буль, Караки-шмаки "
    "Эус-деус-краснодеус бац";
const std::string kLz77Bits = "0100101010010000101";
const std::string kLz78Text = "лорлоралоранранлоран";
const std::string kStudentName = "Бондарев Георгий Русланович";

using Byte = unsigned char;
using CodeTable = std::map<Byte, std::string>;

struct HuffmanNode {
    std::size_t frequency = 0;
    int left = -1;
    int right = -1;
    Byte symbol = 0;
    bool isLeaf = false;
};

struct Lz77Token {
    std::size_t offset = 0;
    std::size_t length = 0;
    Byte nextByte = 0;
    bool hasNextByte = false;
};

struct Lz78Token {
    std::size_t dictionaryIndex = 0;
    Byte nextByte = 0;
    bool hasNextByte = false;
};

std::string readBinaryFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл: " + path);
    }

    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
}

std::string displayByte(Byte byte) {
    if (byte == ' ') {
        return "<пробел>";
    }
    if (byte >= 32 && byte < 127) {
        return std::string(1, static_cast<char>(byte));
    }

    char hex[5];
    std::snprintf(hex, sizeof(hex), "%02X", static_cast<unsigned>(byte));
    return std::string("\\x") + hex;
}

std::map<Byte, std::size_t> countByteFrequencies(const std::string& text) {
    std::map<Byte, std::size_t> frequencies;
    for (Byte byte : text) {
        ++frequencies[byte];
    }
    return frequencies;
}

void buildShannonFanoCodes(
    const std::vector<std::pair<Byte, std::size_t>>& symbols,
    std::size_t first,
    std::size_t last,
    const std::string& prefix,
    CodeTable& codes) {
    if (first == last) {
        codes[symbols[first].first] = prefix.empty() ? "0" : prefix;
        return;
    }

    std::size_t totalFrequency = 0;
    for (std::size_t i = first; i <= last; ++i) {
        totalFrequency += symbols[i].second;
    }

    std::size_t leftFrequency = 0;
    std::size_t split = first;
    std::size_t bestDifference = totalFrequency;

    for (std::size_t i = first; i < last; ++i) {
        leftFrequency += symbols[i].second;
        const std::size_t rightFrequency = totalFrequency - leftFrequency;
        const std::size_t difference = leftFrequency > rightFrequency
            ? leftFrequency - rightFrequency
            : rightFrequency - leftFrequency;

        if (difference < bestDifference) {
            bestDifference = difference;
            split = i;
        }
    }

    buildShannonFanoCodes(symbols, first, split, prefix + '0', codes);
    buildShannonFanoCodes(symbols, split + 1, last, prefix + '1', codes);
}

CodeTable makeShannonFanoCodes(const std::string& text) {
    const auto frequencies = countByteFrequencies(text);
    std::vector<std::pair<Byte, std::size_t>> symbols(
        frequencies.begin(), frequencies.end());

    std::sort(symbols.begin(), symbols.end(), [](const auto& left, const auto& right) {
        if (left.second != right.second) {
            return left.second > right.second;
        }
        return left.first < right.first;
    });

    CodeTable codes;
    if (!symbols.empty()) {
        buildShannonFanoCodes(symbols, 0, symbols.size() - 1, "", codes);
    }
    return codes;
}

CodeTable makeHuffmanCodes(const std::string& text) {
    const auto frequencies = countByteFrequencies(text);
    std::vector<HuffmanNode> nodes;
    using QueueEntry = std::pair<std::size_t, int>;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> queue;

    for (const auto& [symbol, frequency] : frequencies) {
        nodes.push_back({frequency, -1, -1, symbol, true});
        queue.push({frequency, static_cast<int>(nodes.size() - 1)});
    }

    if (nodes.empty()) {
        return {};
    }

    while (queue.size() > 1) {
        const auto left = queue.top();
        queue.pop();
        const auto right = queue.top();
        queue.pop();

        nodes.push_back({left.first + right.first, left.second, right.second, 0, false});
        queue.push({nodes.back().frequency, static_cast<int>(nodes.size() - 1)});
    }

    CodeTable codes;
    const auto visit = [&nodes, &codes](const auto& self, int nodeIndex,
                                        const std::string& prefix) -> void {
        const HuffmanNode& node = nodes[nodeIndex];
        if (node.isLeaf) {
            codes[node.symbol] = prefix.empty() ? "0" : prefix;
            return;
        }
        self(self, node.left, prefix + '0');
        self(self, node.right, prefix + '1');
    };
    visit(visit, queue.top().second, "");
    return codes;
}

using UnicodeSymbol = std::uint32_t;
using UnicodeCodeTable = std::map<UnicodeSymbol, std::string>;

struct UnicodeHuffmanNode {
    std::size_t frequency = 0;
    int left = -1;
    int right = -1;
    UnicodeSymbol symbol = 0;
    bool isLeaf = false;
};

std::vector<UnicodeSymbol> decodeUtf8(const std::string& text) {
    std::vector<UnicodeSymbol> symbols;
    for (std::size_t i = 0; i < text.size();) {
        const Byte first = static_cast<Byte>(text[i]);
        std::size_t byteCount = 0;
        UnicodeSymbol symbol = 0;
        if ((first & 0x80) == 0) {
            byteCount = 1;
            symbol = first;
        } else if ((first & 0xE0) == 0xC0) {
            byteCount = 2;
            symbol = first & 0x1F;
        } else if ((first & 0xF0) == 0xE0) {
            byteCount = 3;
            symbol = first & 0x0F;
        } else if ((first & 0xF8) == 0xF0) {
            byteCount = 4;
            symbol = first & 0x07;
        } else {
            throw std::runtime_error("Некорректный UTF-8: неверный начальный байт");
        }
        if (i + byteCount > text.size()) {
            throw std::runtime_error("Некорректный UTF-8: неполный символ в конце строки");
        }
        for (std::size_t j = 1; j < byteCount; ++j) {
            const Byte next = static_cast<Byte>(text[i + j]);
            if ((next & 0xC0) != 0x80) {
                throw std::runtime_error("Некорректный UTF-8: ошибка продолжения символа");
            }
            symbol = (symbol << 6) | (next & 0x3F);
        }
        symbols.push_back(symbol);
        i += byteCount;
    }
    return symbols;
}

std::string encodeUtf8Symbol(UnicodeSymbol symbol) {
    std::string result;
    if (symbol <= 0x7F) {
        result += static_cast<char>(symbol);
    } else if (symbol <= 0x7FF) {
        result += static_cast<char>(0xC0 | (symbol >> 6));
        result += static_cast<char>(0x80 | (symbol & 0x3F));
    } else if (symbol <= 0xFFFF) {
        result += static_cast<char>(0xE0 | (symbol >> 12));
        result += static_cast<char>(0x80 | ((symbol >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (symbol & 0x3F));
    } else {
        result += static_cast<char>(0xF0 | (symbol >> 18));
        result += static_cast<char>(0x80 | ((symbol >> 12) & 0x3F));
        result += static_cast<char>(0x80 | ((symbol >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (symbol & 0x3F));
    }
    return result;
}

void buildUnicodeShannonFanoCodes(
    const std::vector<std::pair<UnicodeSymbol, std::size_t>>& symbols,
    std::size_t first, std::size_t last, const std::string& prefix,
    UnicodeCodeTable& codes) {
    if (first == last) {
        codes[symbols[first].first] = prefix.empty() ? "0" : prefix;
        return;
    }
    std::size_t total = 0;
    for (std::size_t i = first; i <= last; ++i) total += symbols[i].second;
    std::size_t left = 0, split = first, bestDifference = total;
    for (std::size_t i = first; i < last; ++i) {
        left += symbols[i].second;
        const std::size_t right = total - left;
        const std::size_t difference = left > right ? left - right : right - left;
        if (difference < bestDifference) {
            bestDifference = difference;
            split = i;
        }
    }
    buildUnicodeShannonFanoCodes(symbols, first, split, prefix + '0', codes);
    buildUnicodeShannonFanoCodes(symbols, split + 1, last, prefix + '1', codes);
}

UnicodeCodeTable makeUnicodeShannonFanoCodes(const std::string& text) {
    std::map<UnicodeSymbol, std::size_t> frequencies;
    for (UnicodeSymbol symbol : decodeUtf8(text)) ++frequencies[symbol];
    std::vector<std::pair<UnicodeSymbol, std::size_t>> symbols(
        frequencies.begin(), frequencies.end());
    std::sort(symbols.begin(), symbols.end(), [](const auto& left, const auto& right) {
        if (left.second != right.second) return left.second > right.second;
        return left.first < right.first;
    });
    UnicodeCodeTable codes;
    if (!symbols.empty()) {
        buildUnicodeShannonFanoCodes(symbols, 0, symbols.size() - 1, "", codes);
    }
    return codes;
}

UnicodeCodeTable makeUnicodeHuffmanCodes(const std::string& text) {
    std::map<UnicodeSymbol, std::size_t> frequencies;
    for (UnicodeSymbol symbol : decodeUtf8(text)) ++frequencies[symbol];

    std::vector<UnicodeHuffmanNode> nodes;
    using QueueEntry = std::pair<std::size_t, int>;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> queue;
    for (const auto& [symbol, frequency] : frequencies) {
        nodes.push_back({frequency, -1, -1, symbol, true});
        queue.push({frequency, static_cast<int>(nodes.size() - 1)});
    }
    if (nodes.empty()) return {};

    while (queue.size() > 1) {
        const auto left = queue.top(); queue.pop();
        const auto right = queue.top(); queue.pop();
        nodes.push_back({left.first + right.first, left.second, right.second, 0, false});
        queue.push({nodes.back().frequency, static_cast<int>(nodes.size() - 1)});
    }

    UnicodeCodeTable codes;
    const auto visit = [&nodes, &codes](const auto& self, int nodeIndex,
                                        const std::string& prefix) -> void {
        const auto& node = nodes[nodeIndex];
        if (node.isLeaf) {
            codes[node.symbol] = prefix.empty() ? "0" : prefix;
            return;
        }
        self(self, node.left, prefix + '0');
        self(self, node.right, prefix + '1');
    };
    visit(visit, queue.top().second, "");
    return codes;
}

std::string encodeUnicode(const std::string& text, const UnicodeCodeTable& codes) {
    std::string bits;
    for (UnicodeSymbol symbol : decodeUtf8(text)) bits += codes.at(symbol);
    return bits;
}

std::string decodeUnicode(const std::string& bits, const UnicodeCodeTable& codes) {
    std::map<std::string, UnicodeSymbol> reverseCodes;
    for (const auto& [symbol, code] : codes) reverseCodes[code] = symbol;
    std::string decoded, currentCode;
    for (char bit : bits) {
        if (bit != '0' && bit != '1') throw std::runtime_error("Код содержит не двоичный символ");
        currentCode += bit;
        const auto found = reverseCodes.find(currentCode);
        if (found != reverseCodes.end()) {
            decoded += encodeUtf8Symbol(found->second);
            currentCode.clear();
        }
    }
    if (!currentCode.empty()) throw std::runtime_error("Неполный префикс в конце битового потока");
    return decoded;
}

struct DisplayTreeNode {
    int child[2] = {-1, -1};
    UnicodeSymbol symbol = 0;
    std::size_t frequency = 0;
    bool isLeaf = false;
};

void printTreeBranches(const std::vector<DisplayTreeNode>& tree, int nodeIndex,
                       const std::string& prefix) {
    std::vector<int> branches;
    for (int bit = 0; bit <= 1; ++bit) {
        if (tree[nodeIndex].child[bit] != -1) branches.push_back(bit);
    }
    for (std::size_t i = 0; i < branches.size(); ++i) {
        const int bit = branches[i];
        const int childIndex = tree[nodeIndex].child[bit];
        const bool isLast = i + 1 == branches.size();
        const auto& child = tree[childIndex];
        std::cout << prefix << (isLast ? "└── " : "├── ") << bit
                  << " (частота " << child.frequency << ')';
        if (child.isLeaf) {
            const std::string symbol = child.symbol == ' '
                ? "<пробел>"
                : encodeUtf8Symbol(child.symbol);
            std::cout << " → «" << symbol << "»";
        }
        std::cout << '\n';
        printTreeBranches(tree, childIndex, prefix + (isLast ? "    " : "│   "));
    }
}

void printUnicodeCodeTree(const UnicodeCodeTable& codes,
                          const std::map<UnicodeSymbol, std::size_t>& frequencies) {
    std::vector<DisplayTreeNode> tree(1);
    for (const auto& [symbol, code] : codes) {
        int nodeIndex = 0;
        tree[nodeIndex].frequency += frequencies.at(symbol);
        for (char bit : code) {
            const int branch = bit - '0';
            if (tree[nodeIndex].child[branch] == -1) {
                tree[nodeIndex].child[branch] = static_cast<int>(tree.size());
                tree.emplace_back();
            }
            nodeIndex = tree[nodeIndex].child[branch];
            tree[nodeIndex].frequency += frequencies.at(symbol);
        }
        tree[nodeIndex].symbol = symbol;
        tree[nodeIndex].isLeaf = true;
    }

    std::cout << "\nДерево префиксного кода (ветви помечены 0/1):\n"
              << "корень (частота " << tree[0].frequency << ")\n";
    printTreeBranches(tree, 0, "");
}

void runUnicodePrefixEncoding(const std::string& text, const std::string& algorithmName,
                              const UnicodeCodeTable& codes) {
    const auto symbols = decodeUtf8(text);
    if (symbols.empty()) {
        std::cout << "Входная строка пуста.\n";
        return;
    }
    std::map<UnicodeSymbol, std::size_t> frequencies;
    for (UnicodeSymbol symbol : symbols) ++frequencies[symbol];

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "\nКоды «" << algorithmName << "» (символы Unicode):\n"
              << "Символ\tЧастота\tВероятность\tКод\n";
    for (const auto& [symbol, frequency] : frequencies) {
        std::cout << encodeUtf8Symbol(symbol) << '\t' << frequency << '\t'
                  << static_cast<double>(frequency) / symbols.size() << '\t'
                  << codes.at(symbol) << '\n';
    }
    if (algorithmName == "Хаффман") {
        printUnicodeCodeTree(codes, frequencies);
    }

    const std::string bits = encodeUnicode(text, codes);
    const double averageLength = static_cast<double>(bits.size()) / symbols.size();
    double variance = 0.0;
    for (const auto& [symbol, frequency] : frequencies) {
        const double probability = static_cast<double>(frequency) / symbols.size();
        const double difference = static_cast<double>(codes.at(symbol).size()) - averageLength;
        variance += probability * difference * difference;
    }
    std::size_t fixedBitsPerSymbol = frequencies.size() <= 1 ? 1 : 0;
    while (frequencies.size() > 1 &&
           (std::size_t{1} << fixedBitsPerSymbol) < frequencies.size()) {
        ++fixedBitsPerSymbol;
    }
    const std::size_t fixedCodeSize = fixedBitsPerSymbol * symbols.size();
    const std::size_t asciiSize = symbols.size() * 8;

    std::cout << "\nЗакодированная строка: " << bits << '\n'
              << "Символов: " << symbols.size() << "; уникальных символов: "
              << frequencies.size() << '\n'
              << "Длина кода: " << bits.size() << " бит\n"
              << "Средняя длина: " << averageLength << " бит/символ\n"
              << "Дисперсия длины: " << variance << '\n'
              << "Экономия относительно ASCII (8 бит/символ): "
              << 100.0 * (1.0 - static_cast<double>(bits.size()) / asciiSize) << "%\n"
              << "Равномерный код: " << fixedBitsPerSymbol << " бит/символ, экономия: "
              << 100.0 * (1.0 - static_cast<double>(bits.size()) / fixedCodeSize) << "%\n"
              << "Декодирование: "
              << (decodeUnicode(bits, codes) == text ? "успешно" : "ошибка") << '\n';
}

std::string encodeBits(const std::string& text, const CodeTable& codes) {
    std::string bits;
    for (Byte byte : text) {
        const auto code = codes.find(byte);
        if (code == codes.end()) {
            throw std::runtime_error("Для входного байта не найден код");
        }
        bits += code->second;
    }
    return bits;
}

std::string decodeBits(const std::string& bits, const CodeTable& codes) {
    std::map<std::string, Byte> reverseCodes;
    for (const auto& [symbol, code] : codes) {
        reverseCodes[code] = symbol;
    }

    std::string decoded;
    std::string currentCode;
    for (char bit : bits) {
        if (bit != '0' && bit != '1') {
            throw std::runtime_error("Закодированная строка содержит не 0 и не 1");
        }
        currentCode += bit;
        const auto symbol = reverseCodes.find(currentCode);
        if (symbol != reverseCodes.end()) {
            decoded += static_cast<char>(symbol->second);
            currentCode.clear();
        }
    }

    if (!currentCode.empty()) {
        throw std::runtime_error("Последовательность битов завершилась неполным кодом");
    }
    return decoded;
}

void printCodeTable(const std::string& text, const CodeTable& codes,
                    const std::string& algorithmName) {
    const auto frequencies = countByteFrequencies(text);
    std::cout << "\nТаблица кодов «" << algorithmName << "» (символы — байты UTF-8):\n";
    std::cout << "Байт\tЧастота\tКод\n";
    for (const auto& [byte, frequency] : frequencies) {
        std::cout << displayByte(byte) << '\t' << frequency << '\t'
                  << codes.at(byte) << '\n';
    }
}

void runPrefixEncoding(const std::string& text, const std::string& algorithmName,
                       const CodeTable& codes, bool showEncodedData = true) {
    if (text.empty()) {
        std::cout << "Входная строка пуста.\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    if (showEncodedData) {
        printCodeTable(text, codes, algorithmName);
    }
    const std::string bits = encodeBits(text, codes);
    const std::string restored = decodeBits(bits, codes);
    const double saving = 100.0 * (1.0 - static_cast<double>(bits.size()) /
                                           static_cast<double>(text.size() * 8));

    if (showEncodedData) {
        std::cout << "Закодированный поток: " << bits << '\n';
    }
    std::cout << "Исходный размер: " << text.size() * 8 << " бит\n"
              << "Размер кода без заголовка: " << bits.size() << " бит\n"
              << "Теоретическая экономия: " << saving << "%\n"
              << "Декодирование: " << (restored == text ? "успешно" : "ошибка") << '\n';
}

std::vector<Lz77Token> encodeLz77(const std::string& text, std::size_t windowSize = 8) {
    std::vector<Lz77Token> tokens;
    std::size_t position = 0;

    while (position < text.size()) {
        const std::size_t windowStart = position > windowSize ? position - windowSize : 0;
        std::size_t bestLength = 0;
        std::size_t bestPosition = 0;

        for (std::size_t candidate = windowStart; candidate < position; ++candidate) {
            std::size_t length = 0;
            while (position + length < text.size() &&
                   candidate + length < position &&
                   text[candidate + length] == text[position + length]) {
                ++length;
            }
            if (length > bestLength) {
                bestLength = length;
                bestPosition = candidate;
            }
        }

        const bool hasNextByte = position + bestLength < text.size();
        const Byte nextByte = hasNextByte
            ? static_cast<Byte>(text[position + bestLength])
            : 0;
        const std::size_t offset = bestLength == 0 ? 0 : position - bestPosition;
        tokens.push_back({offset, bestLength, nextByte, hasNextByte});
        position += bestLength + (hasNextByte ? 1 : 0);
    }
    return tokens;
}

std::string decodeLz77(const std::vector<Lz77Token>& tokens) {
    std::string decoded;
    for (const Lz77Token& token : tokens) {
        if (token.length > 0 &&
            (token.offset == 0 || token.offset > decoded.size())) {
            throw std::runtime_error("Некорректная ссылка в потоке LZ77");
        }

        for (std::size_t i = 0; i < token.length; ++i) {
            decoded += decoded[decoded.size() - token.offset];
        }
        if (token.hasNextByte) {
            decoded += static_cast<char>(token.nextByte);
        }
    }
    return decoded;
}

std::vector<Lz78Token> encodeLz78(const std::string& text) {
    std::map<std::string, std::size_t> dictionary;
    std::vector<Lz78Token> tokens;
    std::size_t nextDictionaryIndex = 1;
    std::size_t position = 0;

    while (position < text.size()) {
        std::size_t matchedLength = 0;
        std::string candidate;

        for (std::size_t i = position; i < text.size(); ++i) {
            candidate += text[i];
            if (dictionary.count(candidate) == 0) {
                break;
            }
            matchedLength = i - position + 1;
        }

        const std::size_t nextPosition = position + matchedLength;
        if (nextPosition == text.size()) {
            tokens.push_back({dictionary.at(text.substr(position, matchedLength)), 0, false});
            break;
        }

        const std::size_t prefixIndex = matchedLength == 0
            ? 0
            : dictionary.at(text.substr(position, matchedLength));
        const Byte nextByte = static_cast<Byte>(text[nextPosition]);
        tokens.push_back({prefixIndex, nextByte, true});

        dictionary[text.substr(position, matchedLength + 1)] = nextDictionaryIndex++;
        position = nextPosition + 1;
    }
    return tokens;
}

std::string decodeLz78(const std::vector<Lz78Token>& tokens) {
    std::vector<std::string> dictionary(1); // Индекс 0 соответствует пустой строке.
    std::string decoded;

    for (const Lz78Token& token : tokens) {
        if (token.dictionaryIndex >= dictionary.size()) {
            throw std::runtime_error("Некорректный индекс в потоке LZ78");
        }

        std::string phrase = dictionary[token.dictionaryIndex];
        if (token.hasNextByte) {
            phrase += static_cast<char>(token.nextByte);
        }
        decoded += phrase;
        if (token.hasNextByte) {
            dictionary.push_back(phrase);
        }
    }
    return decoded;
}

void runLz77Variant() {
    const auto tokens = encodeLz77(kLz77Bits);
    std::cout << "Вход LZ77: " << kLz77Bits << "\nТокены (offset, length, next):\n";
    for (const Lz77Token& token : tokens) {
        const std::string next = token.hasNextByte
            ? std::string(1, static_cast<char>(token.nextByte))
            : "EOF";
        std::cout << '(' << token.offset << ", " << token.length << ", "
                  << next << ")\n";
    }
    std::cout << "Восстановление: "
              << (decodeLz77(tokens) == kLz77Bits ? "OK" : "ОШИБКА") << '\n';
}

void runLz78Variant() {
    const auto tokens = encodeLz78(kLz78Text);
    std::cout << "Вход LZ78: " << kLz78Text
              << "\nТокены (индекс словаря, следующий байт):\n";
    for (const Lz78Token& token : tokens) {
        const std::string next = token.hasNextByte
            ? displayByte(token.nextByte)
            : "EOF";
        std::cout << '(' << token.dictionaryIndex << ", " << next << ")\n";
    }
    std::cout << "Восстановление: "
              << (decodeLz78(tokens) == kLz78Text ? "OK" : "ОШИБКА") << '\n';
}

bool runSelfTests() {
    const CodeTable shannonCodes = makeShannonFanoCodes(kShannonFanoText);
    const UnicodeCodeTable huffmanCodes = makeUnicodeHuffmanCodes(kStudentName);
    const UnicodeCodeTable unicodeShannonCodes = makeUnicodeShannonFanoCodes(kShannonFanoText);
    if (decodeUnicode(encodeUnicode(kShannonFanoText, unicodeShannonCodes),
                      unicodeShannonCodes) != kShannonFanoText) {
        return false;
    }
    if (decodeBits(encodeBits(kShannonFanoText, shannonCodes), shannonCodes) !=
        kShannonFanoText) {
        return false;
    }
    const std::string customText = "Проверка своей строки 123";
    const auto customShannonCodes = makeUnicodeShannonFanoCodes(customText);
    const auto customHuffmanCodes = makeUnicodeHuffmanCodes(customText);
    if (decodeUnicode(encodeUnicode(customText, customShannonCodes), customShannonCodes) !=
            customText ||
        decodeUnicode(encodeUnicode(customText, customHuffmanCodes), customHuffmanCodes) !=
            customText) {
        return false;
    }
    if (decodeUnicode(encodeUnicode(kStudentName, huffmanCodes), huffmanCodes) !=
        kStudentName) {
        return false;
    }
    if (decodeLz77(encodeLz77(kLz77Bits)) != kLz77Bits ||
        decodeLz78(encodeLz78(kLz78Text)) != kLz78Text) {
        return false;
    }

    for (const std::string& edgeCase : {std::string{}, std::string("A"), std::string("AAAA")}) {
        const auto codes = makeUnicodeHuffmanCodes(edgeCase);
        if (decodeUnicode(encodeUnicode(edgeCase, codes), codes) != edgeCase) {
            return false;
        }
    }
    return true;
}

void runCustomTextEncoding() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::string text;
    std::cout << "Введите строку для кодирования: ";
    std::getline(std::cin, text);
    if (text.empty()) {
        std::cout << "Строка пустая — кодировать нечего.\n";
        return;
    }

    int method = 0;
    std::cout << "Выберите метод: 1 — Шеннон—Фано, 2 — Хаффман: ";
    if (!(std::cin >> method) || (method != 1 && method != 2)) {
        std::cout << "Нужно выбрать 1 или 2.\n";
        std::cin.clear();
        return;
    }
    if (method == 1) {
        runUnicodePrefixEncoding(text, "Шеннон—Фано", makeUnicodeShannonFanoCodes(text));
    } else {
        runUnicodePrefixEncoding(text, "Хаффман", makeUnicodeHuffmanCodes(text));
    }
}

void showMenu() {
    std::cout << "\n=== Практическая работа 8.1, вариант 3 ===\n"
              << "1. Кодирование фразы варианта 3 методом Шеннона—Фано\n"
              << "2. Кодирование ФИО методом Хаффмана\n"
              << "3. Сжатие варианта 3 методом LZ77\n"
              << "4. Сжатие варианта 3 методом LZ78\n"
              << "5. Запустить самопроверку\n"
              << "6. Ввести собственную строку для кодирования\n"
              << "0. Выход\n"
              << "Выберите действие: ";
}

int runInteractiveMenu() {
    while (true) {
        showMenu();
        int choice = -1;
        if (!(std::cin >> choice)) {
            return 0;
        }

        switch (choice) {
        case 1:
            runUnicodePrefixEncoding(kShannonFanoText, "Шеннон—Фано",
                                     makeUnicodeShannonFanoCodes(kShannonFanoText));
            break;
        case 2:
            runUnicodePrefixEncoding(kStudentName, "Хаффман",
                                     makeUnicodeHuffmanCodes(kStudentName));
            break;
        case 3:
            runLz77Variant();
            break;
        case 4:
            runLz78Variant();
            break;
        case 5:
            std::cout << (runSelfTests() ? "Все проверки пройдены\n"
                                         : "Проверка завершилась ошибкой\n");
            break;
        case 6:
            runCustomTextEncoding();
            break;
        case 0:
            return 0;
        default:
            std::cout << "Нет такого пункта меню. Выберите значение от 0 до 6.\n";
            break;
        }
    }
}

} // namespace

namespace pr4 {

bool selfTest() {
    return runSelfTests();
}

int interactiveMenu() {
    return runInteractiveMenu();
}

void showVariantTasks() {
    runLz77Variant();
    runLz78Variant();
}

void compressFile(const std::string& path) {
    const std::string text = readBinaryFile(path);
    runPrefixEncoding(text, "Шеннон—Фано", makeShannonFanoCodes(text), false);
    runPrefixEncoding(text, "Хаффман", makeHuffmanCodes(text), false);
}

void encodeName(const std::string& name) {
    runUnicodePrefixEncoding(name, "Хаффман", makeUnicodeHuffmanCodes(name));
}

std::string defaultStudentName() {
    return kStudentName;
}

} // namespace pr4
