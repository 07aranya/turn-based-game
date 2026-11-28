#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

// Huffman Coding for Lossless Save File Compression
// Demonstrates:
// - Character frequency analysis O(N)
// - Min-heap priority queue to build optimal prefix tree O(K log K)
// - Bit-level encoding / packing
// - Exact lossless decompression / decoding O(N)
class Huffman {
public:
    struct HuffmanNode {
        char ch;
        int freq;
        std::shared_ptr<HuffmanNode> left;
        std::shared_ptr<HuffmanNode> right;

        HuffmanNode(char c, int f)
            : ch(c), freq(f), left(nullptr), right(nullptr) {}

        HuffmanNode(int f, std::shared_ptr<HuffmanNode> l, std::shared_ptr<HuffmanNode> r)
            : ch('\0'), freq(f), left(std::move(l)), right(std::move(r)) {}

        bool isLeaf() const {
            return !left && !right;
        }
    };

    struct CompressedData {
        std::vector<uint8_t> bytes;
        std::size_t originalSize = 0;
        std::size_t bitCount = 0;
        std::map<char, int> frequencyTable;
    };

    // Compresses raw text string into compact byte stream
    static CompressedData compress(const std::string& input);

    // Decompresses byte stream back to original text string
    static std::string decompress(const CompressedData& data);

    // File helpers for savedgame.bin
    static bool saveToFile(const std::string& filepath, const std::string& rawText);
    static bool loadFromFile(const std::string& filepath, std::string& outRawText);

private:
    static void buildCodeTable(const std::shared_ptr<HuffmanNode>& node,
                               const std::string& currentCode,
                               std::map<char, std::string>& codeTable);

    static std::shared_ptr<HuffmanNode> buildTree(const std::map<char, int>& freqTable);
};

#endif // HUFFMAN_H
