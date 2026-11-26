#ifndef PRODUCT_DESCRIPTION_REPOSITORY_H
#define PRODUCT_DESCRIPTION_REPOSITORY_H

#include "../core/HashTable.h"
#include "../core/Vector.h"
#include "../utils/FileHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"
#include "../utils/SchemaHelper.h"
#include <fstream>
#include <sstream>
#include <string>

struct ProductDescriptionRecord {
    std::string productId;
    std::string shortHighlights;
    std::string description;

    static std::string encodeNewlines(const std::string& input) {
        std::string out;
        for (char c : input) {
            if (c == '\n') out += "\\n";
            else if (c == '\r') continue;
            else out += c;
        }
        return out;
    }

    static std::string decodeNewlines(const std::string& input) {
        std::string out;
        for (size_t i = 0; i < input.size(); ++i) {
            if (input[i] == '\\' && i + 1 < input.size() && input[i + 1] == 'n') {
                out += '\n';
                ++i;
            } else {
                out += input[i];
            }
        }
        return out;
    }

    std::string toFileLine() const {
        return TextCodec::escapeField(productId) + "|" +
               TextCodec::escapeField(shortHighlights) + "|" +
               TextCodec::escapeField(description);
    }

    static bool fromFileLine(const std::string& line, ProductDescriptionRecord& out) {
        if (line.empty() || line[0] == '#') return false;
        auto tokens = TextCodec::splitFields(line, '|');
        if (tokens.getSize() < 3) return false;

        out.productId = StringHelper::trim(TextCodec::unescape(tokens[0]));
        if (out.productId == "productId" || out.productId.empty()) return false;

        out.shortHighlights = TextCodec::unescape(tokens[1]);
        out.description = TextCodec::unescape(tokens[2]);
        return true;
    }
};

class ProductDescriptionRepository {
private:
    std::string filePath;
    Vector<ProductDescriptionRecord> records;
    HashTable<std::string, size_t> indexByProductId;

    void rebuildIndex() {
        indexByProductId.clear();
        for (size_t i = 0; i < records.size(); ++i) {
            indexByProductId[records[i].productId] = i;
        }
    }

public:
    ProductDescriptionRepository(std::string path = "data/Device/ProductDescriptions.txt")
        : filePath(path) {}

    const std::string& getFilePath() const { return filePath; }
    std::string getResolvedFilePath() const { return PathHelper::resolveDataPath(filePath); }
    const Vector<ProductDescriptionRecord>& getAll() const { return records; }

    bool loadFromFile() {
        records.clear();
        indexByProductId.clear();
        std::string resolved = PathHelper::resolveDataPath(filePath);
        std::ifstream file(resolved);
        if (!file.is_open()) return false;

        std::string line;
        bool isFirstNonEmpty = true;
        int lineNum = 0;
        while (std::getline(file, line)) {
            ++lineNum;
            if (lineNum == 1) StringHelper::stripUtf8Bom(line);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (StringHelper::trim(line).empty()) continue;

            if (isFirstNonEmpty) {
                isFirstNonEmpty = false;
                auto kind = SchemaHelper::inspectFirstLine(
                    line,
                    SchemaHelper::PRODUCT_DESCRIPTIONS_HEADER,
                    {},
                    resolved,
                    [](const std::string& l) {
                        return SchemaHelper::looksLikePrefixedRecord(l, "PHN");
                    });
                if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                    continue;
                }
            }

            ProductDescriptionRecord rec;
            if (ProductDescriptionRecord::fromFileLine(line, rec)) {
                const size_t* idxPtr = indexByProductId.find(rec.productId);
                if (idxPtr != nullptr && *idxPtr < records.size()) {
                    records[*idxPtr] = rec;
                } else {
                    indexByProductId[rec.productId] = records.size();
                    records.push_back(rec);
                }
            }
        }
        return true;
    }

    bool saveToFile() const {
        std::string resolved = PathHelper::resolveDataPath(filePath);
        return FileHelper::atomicWrite(resolved, [&](std::ofstream& out) {
            out << SchemaHelper::PRODUCT_DESCRIPTIONS_HEADER << "\n";
            for (const auto& r : records) {
                out << r.toFileLine() << "\n";
            }
            return out.good();
        });
    }

    const ProductDescriptionRecord* findByProductId(const std::string& productId) const {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            return &records[*idxPtr];
        }
        return nullptr;
    }

    ProductDescriptionRecord getByProductId(const std::string& productId) const {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            return records[*idxPtr];
        }
        ProductDescriptionRecord def;
        def.productId = productId;
        return def;
    }

    void setByProductId(const ProductDescriptionRecord& record) {
        const size_t* idxPtr = indexByProductId.find(record.productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            records[*idxPtr] = record;
            return;
        }
        indexByProductId[record.productId] = records.size();
        records.push_back(record);
    }

    void removeByProductId(const std::string& productId) {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr == nullptr || *idxPtr >= records.size()) {
            return;
        }
        records.removeAt(static_cast<int>(*idxPtr));
        rebuildIndex();
    }
};

#endif // PRODUCT_DESCRIPTION_REPOSITORY_H
