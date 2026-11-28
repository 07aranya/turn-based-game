#include "Huffman.h"
#include <fstream>
#include <queue>
#include <vector>

namespace {
struct NodeComparator {
    bool operator()(const std::shared_ptr<Huffman::HuffmanNode>& a,
                    const std::shared_ptr<Huffman::HuffmanNode>& b) const {
        return a->freq > b->freq; // Min-heap by frequency
    }
};
}

std::shared_ptr<Huffman::HuffmanNode> Huffman::buildTree(const std::map<char, int>& freqTable) {
    if (freqTable.empty()) return nullptr;

    std::priority_queue<std::shared_ptr<HuffmanNode>,
                        std::vector<std::shared_ptr<HuffmanNode>>,
                        NodeComparator> minHeap;

    for (const auto& pair : freqTable) {
        minHeap.push(std::make_shared<HuffmanNode>(pair.first, pair.second));
    }

    if (minHeap.size() == 1) {
        auto only = minHeap.top();
        minHeap.pop();
        return std::make_shared<HuffmanNode>(only->freq, only, nullptr);
    }

    while (minHeap.size() > 1) {
        auto left = minHeap.top();
        minHeap.pop();
        auto right = minHeap.top();
        minHeap.pop();

        int sumFreq = left->freq + right->freq;
        auto parent = std::make_shared<HuffmanNode>(sumFreq, left, right);
        minHeap.push(parent);
    }

    return minHeap.top();
}

void Huffman::buildCodeTable(const std::shared_ptr<HuffmanNode>& node,
                             const std::string& currentCode,
                             std::map<char, std::string>& codeTable) {
    if (!node) return;

    if (node->isLeaf()) {
        codeTable[node->ch] = currentCode.empty() ? "0" : currentCode;
        return;
    }

    buildCodeTable(node->left, currentCode + "0", codeTable);
    buildCodeTable(node->right, currentCode + "1", codeTable);
}

Huffman::CompressedData Huffman::compress(const std::string& input) {
    CompressedData result;
    result.originalSize = input.size();
    if (input.empty()) return result;

    for (char c : input) {
        result.frequencyTable[c]++;
    }

    auto root = buildTree(result.frequencyTable);
    std::map<char, std::string> codeTable;
    buildCodeTable(root, "", codeTable);

    std::string bitString;
    for (char c : input) {
        bitString += codeTable[c];
    }
    result.bitCount = bitString.size();

    // Pack bits into bytes
    uint8_t currentByte = 0;
    int bitIndex = 0;
    for (char bit : bitString) {
        if (bit == '1') {
            currentByte |= (1 << (7 - bitIndex));
        }
        bitIndex++;
        if (bitIndex == 8) {
            result.bytes.push_back(currentByte);
            currentByte = 0;
            bitIndex = 0;
        }
    }
    if (bitIndex > 0) {
        result.bytes.push_back(currentByte);
    }

    return result;
}

std::string Huffman::decompress(const CompressedData& data) {
    if (data.originalSize == 0 || data.frequencyTable.empty()) return "";

    auto root = buildTree(data.frequencyTable);
    if (!root) return "";

    // Unpack bytes into bit string
    std::string bitString;
    bitString.reserve(data.bitCount);

    std::size_t bitsRead = 0;
    for (uint8_t byte : data.bytes) {
        for (int i = 7; i >= 0 && bitsRead < data.bitCount; --i) {
            bitString.push_back(((byte >> i) & 1) ? '1' : '0');
            bitsRead++;
        }
    }

    std::string output;
    output.reserve(data.originalSize);

    auto curr = root;
    for (char bit : bitString) {
        if (root->isLeaf()) {
            output.push_back(root->ch);
            continue;
        }

        curr = (bit == '0') ? curr->left : curr->right;
        if (curr && curr->isLeaf()) {
            output.push_back(curr->ch);
            curr = root;
        }
    }

    return output;
}

bool Huffman::saveToFile(const std::string& filepath, const std::string& rawText) {
    CompressedData data = compress(rawText);
    std::ofstream out(filepath, std::ios::binary);
    if (!out) return false;

    // Header: Magic number (0x48554646 = "HUFF")
    const uint32_t magic = 0x48554646;
    out.write(reinterpret_cast<const char*>(&magic), sizeof(magic));

    // Original size and bit count
    uint32_t origSize = static_cast<uint32_t>(data.originalSize);
    uint32_t bitCount = static_cast<uint32_t>(data.bitCount);
    out.write(reinterpret_cast<const char*>(&origSize), sizeof(origSize));
    out.write(reinterpret_cast<const char*>(&bitCount), sizeof(bitCount));

    // Frequency table size
    uint16_t tableSize = static_cast<uint16_t>(data.frequencyTable.size());
    out.write(reinterpret_cast<const char*>(&tableSize), sizeof(tableSize));

    for (const auto& pair : data.frequencyTable) {
        out.put(pair.first);
        uint32_t freq = static_cast<uint32_t>(pair.second);
        out.write(reinterpret_cast<const char*>(&freq), sizeof(freq));
    }

    // Compressed byte payload
    uint32_t byteCount = static_cast<uint32_t>(data.bytes.size());
    out.write(reinterpret_cast<const char*>(&byteCount), sizeof(byteCount));
    if (byteCount > 0) {
        out.write(reinterpret_cast<const char*>(data.bytes.data()), byteCount);
    }

    return out.good();
}

bool Huffman::loadFromFile(const std::string& filepath, std::string& outRawText) {
    std::ifstream in(filepath, std::ios::binary);
    if (!in) return false;

    uint32_t magic = 0;
    in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    if (magic != 0x48554646) return false; // Invalid file format

    CompressedData data;
    uint32_t origSize = 0, bitCount = 0;
    in.read(reinterpret_cast<char*>(&origSize), sizeof(origSize));
    in.read(reinterpret_cast<char*>(&bitCount), sizeof(bitCount));
    data.originalSize = origSize;
    data.bitCount = bitCount;

    uint16_t tableSize = 0;
    in.read(reinterpret_cast<char*>(&tableSize), sizeof(tableSize));

    for (uint16_t i = 0; i < tableSize; ++i) {
        char ch = in.get();
        uint32_t freq = 0;
        in.read(reinterpret_cast<char*>(&freq), sizeof(freq));
        data.frequencyTable[ch] = static_cast<int>(freq);
    }

    uint32_t byteCount = 0;
    in.read(reinterpret_cast<char*>(&byteCount), sizeof(byteCount));
    data.bytes.resize(byteCount);
    if (byteCount > 0) {
        in.read(reinterpret_cast<char*>(data.bytes.data()), byteCount);
    }

    if (!in.good()) return false;

    outRawText = decompress(data);
    return true;
}
