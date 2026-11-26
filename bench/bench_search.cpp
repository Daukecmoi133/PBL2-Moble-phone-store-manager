/**
 * @file bench_search.cpp
 * @brief Chương trình thực nghiệm đo lường hiệu năng các cấu trúc dữ liệu tự cài đặt (PBL2) - Vòng 5 (AVL)
 *
 * Phương pháp thực nghiệm:
 * 1. Tra cứu theo ID (ID Lookup):
 *    - 1.000 truy vấn ngẫu nhiên, thực hiện 10 lần đo độc lập (10 runs).
 *    - QueriesPerRun = 1000. Tính us/query và stddev.
 *    - So sánh: HashTable<K, V> (O(1)) vs Vector<T> duyệt tuyến tính (O(N)).
 *
 * 2. Lọc theo khoảng giá (Price Range Query):
 *    - Đo tại N in {40, 1000, 10000, 100000}.
 *    - Đo 4 độ rộng khoảng chọn lọc: 1%, 10%, 24%, 50% dải giá.
 *    - Thu thập chính xác số phần tử K và tỷ lệ K/N thực tế.
 *    - QueriesPerRun = 100 (lặp 100 lần mỗi run x 10 runs để giảm thiểu nhiễu đo đạc).
 *    - So sánh: AVL<PhonePriceKey, Phone>::findRange (O(log N + K)) vs Vector Linear Scan (O(N)).
 *
 * 3. Kiểm chứng tự cân bằng AVL khi nạp tăng dần (Sorted vs Random Insertion):
 *    - Nạp N phần tử tăng dần (tình huống làm suy biến BST thường) vào AVL và so sánh với nạp ngẫu nhiên.
 *    - Đo tại N in {1000, 5000, 10000}, ghi nhận chiều cao cây và thời gian tra cứu.
 *    - Chứng minh AVL giữ chiều cao O(log N) và không suy biến thành O(N).
 *
 * 4. Chèn phần tử mới (Insertion):
 *    - Mỗi lần chạy tạo cấu trúc mới, chèn đủ N phần tử, chia tổng cho N.
 *    - QueriesPerRun = N x 10 runs.
 *    - So sánh: Vector<T>::push_back (O(1) amortized) vs AVL::insert (O(log N)).
 *
 * Dữ liệu xuất ra file: docs/bao_cao/logs/v5_avl/bench_avl.csv (hoặc tham số dòng lệnh)
 */

#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <cmath>
#include <random>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>

#include "../source/core/Vector.h"
#include "../source/core/HashTable.h"
#include "../source/core/AVL.h"
#include "../source/models/Phone.h"

// Khóa phức hợp định giá cho cây AVL: (price, id)
struct PhonePriceKey {
    double price;
    std::string id;

    bool operator<(const PhonePriceKey& other) const {
        if (price != other.price) return price < other.price;
        return id < other.id;
    }
    bool operator>(const PhonePriceKey& other) const {
        if (price != other.price) return price > other.price;
        return id > other.id;
    }
    bool operator<=(const PhonePriceKey& other) const { return !(other < *this); }
    bool operator>=(const PhonePriceKey& other) const { return !(*this < other); }
    bool operator==(const PhonePriceKey& other) const {
        return price == other.price && id == other.id;
    }
    bool operator!=(const PhonePriceKey& other) const { return !(*this == other); }
};

struct BenchmarkStat {
    double mean;
    double stddev;
};

BenchmarkStat computeStats(const std::vector<double>& samples) {
    if (samples.empty()) return {0.0, 0.0};
    double sum = 0.0;
    for (double v : samples) sum += v;
    double mean = sum / samples.size();

    double varSum = 0.0;
    for (double v : samples) {
        varSum += (v - mean) * (v - mean);
    }
    double stddev = std::sqrt(varSum / samples.size());
    return {mean, stddev};
}

int main(int argc, char* argv[]) {
    std::cout << "==================================================================\n";
    std::cout << "  PBL2 - DO LUONG THUC NGHIEM HIEU NANG CTDL TU CAI DAT (V5 - AVL)\n";
    std::cout << "==================================================================\n";

    const std::vector<int> N_SIZES = {40, 1000, 10000, 100000};
    const int NUM_RUNS = 10;
    const int ID_LOOKUP_QUERIES = 1000;
    const int RANGE_QUERIES = 100;
    const int DEGENERATE_QUERIES = 1000;
    const uint64_t RANDOM_SEED = 20261113ULL;

    std::string csvPath = "docs/bao_cao/logs/v5_avl/bench_avl.csv";
    if (argc > 1) {
        csvPath = argv[1];
    }
    std::filesystem::path outPath(csvPath);
    if (outPath.has_parent_path()) {
        std::filesystem::create_directories(outPath.parent_path());
    }
    std::ofstream csv(csvPath);
    if (!csv.is_open()) {
        std::cerr << "Loi: Khong the mo file ghi: " << csvPath << "\n";
        return 1;
    }

    csv << "Category,DataStructure,N,RangeWidthPct,Measured_K,K_Ratio,Runs,QueriesPerRun,Mean_us,StdDev_us,TheoreticalComplexity\n";

    // -------------------------------------------------------------------------
    // PHẦN 1: ĐO TRUY VẤN THEO ID (ID LOOKUP) VỚI 1.000 TRUY VẤN
    // -------------------------------------------------------------------------
    std::cout << "\n>>> [PHAN 1] Tra cuu theo ID (1.000 truy van x 10 runs)\n";

    for (int n : N_SIZES) {
        std::mt19937_64 rng(RANDOM_SEED + n);
        std::uniform_int_distribution<long long> priceDist(3000000LL, 45000000LL);
        std::uniform_int_distribution<int> qtyDist(1, 100);

        std::vector<Phone> dataset;
        dataset.reserve(n);
        std::vector<std::string> idList;
        idList.reserve(n);

        for (int i = 0; i < n; ++i) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "PHN-%06d", i + 1);
            std::string id = buf;
            idList.push_back(id);

            double selPrice = static_cast<double>(priceDist(rng));
            double impPrice = selPrice * 0.8;
            int qty = qtyDist(rng);

            dataset.emplace_back(id, "Phone Model " + std::to_string(i + 1), "BrandX", "OS_X",
                                 impPrice, selPrice, qty, "MakerX", "Specs");
        }

        // Chọn 1.000 truy vấn ngẫu nhiên (chọn có hoàn lại nếu N < 1000)
        std::vector<std::string> queryIds;
        queryIds.reserve(ID_LOOKUP_QUERIES);
        std::uniform_int_distribution<int> idxDist(0, n - 1);
        for (int q = 0; q < ID_LOOKUP_QUERIES; ++q) {
            queryIds.push_back(idList[idxDist(rng)]);
        }

        Vector<Phone> customVec;
        HashTable<std::string, Phone> customHash(n * 2 + 1);
        for (const auto& p : dataset) {
            customVec.push_back(p);
            customHash.insert(p.getID(), p);
        }

        // 1.a: Linear Search trên Vector
        std::vector<double> linearPerQueryTimes;
        for (int run = 0; run < NUM_RUNS; ++run) {
            auto start = std::chrono::high_resolution_clock::now();
            volatile int found = 0;
            for (const auto& targetId : queryIds) {
                for (int i = 0; i < customVec.getSize(); ++i) {
                    if (customVec[i].getID() == targetId) {
                        found = found + 1;
                        break;
                    }
                }
            }
            auto end = std::chrono::high_resolution_clock::now();
            double durUs = std::chrono::duration<double, std::micro>(end - start).count();
            linearPerQueryTimes.push_back(durUs / ID_LOOKUP_QUERIES);
        }
        BenchmarkStat linearStat = computeStats(linearPerQueryTimes);

        // 1.b: HashTable Lookup
        std::vector<double> hashPerQueryTimes;
        for (int run = 0; run < NUM_RUNS; ++run) {
            auto start = std::chrono::high_resolution_clock::now();
            volatile int found = 0;
            for (const auto& targetId : queryIds) {
                const Phone* p = customHash.find(targetId);
                if (p != nullptr) {
                    found = found + 1;
                }
            }
            auto end = std::chrono::high_resolution_clock::now();
            double durUs = std::chrono::duration<double, std::micro>(end - start).count();
            hashPerQueryTimes.push_back(durUs / ID_LOOKUP_QUERIES);
        }
        BenchmarkStat hashStat = computeStats(hashPerQueryTimes);

        csv << "ID_Lookup,Vector_LinearScan," << n << ",N/A,N/A,N/A," << NUM_RUNS << "," << ID_LOOKUP_QUERIES << ","
            << std::fixed << std::setprecision(5) << linearStat.mean << ","
            << linearStat.stddev << ",O(N)\n";
        csv << "ID_Lookup,HashTable," << n << ",N/A,N/A,N/A," << NUM_RUNS << "," << ID_LOOKUP_QUERIES << ","
            << std::fixed << std::setprecision(5) << hashStat.mean << ","
            << hashStat.stddev << ",O(1)\n";

        std::cout << "  N = " << std::setw(6) << n
                  << " | Vector Scan: " << std::setw(9) << std::fixed << std::setprecision(4) << linearStat.mean << " us/q (±" << linearStat.stddev << ")"
                  << " | HashTable: " << std::setw(7) << std::fixed << std::setprecision(4) << hashStat.mean << " us/q (±" << hashStat.stddev << ")"
                  << " | Speedup: " << std::setw(7) << std::fixed << std::setprecision(1) << (linearStat.mean / hashStat.mean) << "x\n";
    }

    // -------------------------------------------------------------------------
    // PHẦN 2: LỌC THEO KHOẢNG GIÁ (PRICE RANGE QUERY) VỚI ĐỘ RỘNG 1%, 10%, 24%, 50%
    // -------------------------------------------------------------------------
    std::cout << "\n>>> [PHAN 2] Loc theo khoang gia (Range Query: 1%, 10%, 24%, 50% dai gia; 100 queries/run x 10 runs)\n";

    struct RangeConfig {
        double widthPct;
        double minPrice;
        double maxPrice;
    };

    const double P_SPAN = 90000000.0;
    const double P_CENTER = 55000000.0;
    std::vector<RangeConfig> rangeConfigs = {
        { 1.0,  P_CENTER - 0.005 * P_SPAN, P_CENTER + 0.005 * P_SPAN }, // 1%
        { 10.0, P_CENTER - 0.050 * P_SPAN, P_CENTER + 0.050 * P_SPAN }, // 10%
        { 24.0, P_CENTER - 0.120 * P_SPAN, P_CENTER + 0.120 * P_SPAN }, // 24%
        { 50.0, P_CENTER - 0.250 * P_SPAN, P_CENTER + 0.250 * P_SPAN }  // 50%
    };

    for (int n : N_SIZES) {
        std::mt19937_64 rng(RANDOM_SEED + n * 17);
        std::uniform_real_distribution<double> priceDist(10000000.0, 100000000.0);

        std::vector<Phone> dataset;
        dataset.reserve(n);
        for (int i = 0; i < n; ++i) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "PHN-%06d", i + 1);
            double selPrice = priceDist(rng);
            dataset.emplace_back(buf, "Model " + std::to_string(i + 1), "BrandX", "OS_X",
                                 selPrice * 0.8, selPrice, 10, "MakerX", "Specs");
        }

        Vector<Phone> customVec;
        AVL<PhonePriceKey, Phone> customBst;
        for (const auto& p : dataset) {
            customVec.push_back(p);
            customBst.insert(PhonePriceKey{p.getSellingPrice(), p.getID()}, p);
        }

        for (const auto& rc : rangeConfigs) {
            PhonePriceKey minKey{rc.minPrice, ""};
            PhonePriceKey maxKey{rc.maxPrice, "\x7F\x7F\x7F\x7F\x7F\x7F\x7F\x7F"};

            Vector<Phone> verifyRes = customBst.findRange(minKey, maxKey);
            int measuredK = verifyRes.getSize();
            double kRatio = static_cast<double>(measuredK) / n;

            // 2.a: Vector Linear Scan (100 queries per run)
            std::vector<double> vecTimes;
            for (int run = 0; run < NUM_RUNS; ++run) {
                auto start = std::chrono::high_resolution_clock::now();
                volatile int totalK = 0;
                for (int q = 0; q < RANGE_QUERIES; ++q) {
                    Vector<Phone> inRange;
                    for (int i = 0; i < customVec.getSize(); ++i) {
                        double pr = customVec[i].getSellingPrice();
                        if (pr >= rc.minPrice && pr <= rc.maxPrice) {
                            inRange.push_back(customVec[i]);
                        }
                    }
                    totalK += inRange.getSize();
                }
                auto end = std::chrono::high_resolution_clock::now();
                double durUs = std::chrono::duration<double, std::micro>(end - start).count();
                vecTimes.push_back(durUs / RANGE_QUERIES);
            }
            BenchmarkStat vecStat = computeStats(vecTimes);

            // 2.b: BST findRange (100 queries per run)
            std::vector<double> bstTimes;
            for (int run = 0; run < NUM_RUNS; ++run) {
                auto start = std::chrono::high_resolution_clock::now();
                volatile int totalK = 0;
                for (int q = 0; q < RANGE_QUERIES; ++q) {
                    Vector<Phone> inRange = customBst.findRange(minKey, maxKey);
                    totalK += inRange.getSize();
                }
                auto end = std::chrono::high_resolution_clock::now();
                double durUs = std::chrono::duration<double, std::micro>(end - start).count();
                bstTimes.push_back(durUs / RANGE_QUERIES);
            }
            BenchmarkStat bstStat = computeStats(bstTimes);

            csv << "Price_Range,Vector_LinearScan," << n << "," << rc.widthPct << "%,"
                << measuredK << "," << std::fixed << std::setprecision(4) << kRatio << ","
                << NUM_RUNS << "," << RANGE_QUERIES << ","
                << std::fixed << std::setprecision(4) << vecStat.mean << ","
                << vecStat.stddev << ",O(N)\n";
            csv << "Price_Range,AVL_findRange," << n << "," << rc.widthPct << "%,"
                << measuredK << "," << std::fixed << std::setprecision(4) << kRatio << ","
                << NUM_RUNS << "," << RANGE_QUERIES << ","
                << std::fixed << std::setprecision(4) << bstStat.mean << ","
                << bstStat.stddev << ",O(log N + K)\n";

            std::cout << "  N = " << std::setw(6) << n
                      << " | Khoang: " << std::setw(3) << static_cast<int>(rc.widthPct) << "%"
                      << " | K = " << std::setw(6) << measuredK << " (" << std::fixed << std::setprecision(1) << (kRatio * 100.0) << "%)"
                      << " | Vector: " << std::setw(9) << std::fixed << std::setprecision(2) << vecStat.mean << " us"
                      << " | AVL: " << std::setw(9) << std::fixed << std::setprecision(2) << bstStat.mean << " us\n";
        }
    }

    // -------------------------------------------------------------------------
    // PHẦN 3: KIỂM CHỨNG CÂN BẰNG AVL KHI NẠP TĂNG DẦN VS NGẪU NHIÊN
    // -------------------------------------------------------------------------
    std::cout << "\n>>> [PHAN 3] Kiem chung tu can bang AVL (Nap tang dan vs Nap ngau nhien)\n";

    const std::vector<int> DEGENERATE_N = {1000, 5000, 10000};
    for (int n : DEGENERATE_N) {
        std::vector<Phone> sortedData;
        sortedData.reserve(n);
        std::vector<std::string> idList;
        idList.reserve(n);

        for (int i = 0; i < n; ++i) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "PHN-%06d", i + 1);
            std::string id = buf;
            idList.push_back(id);
            double price = 10000000.0 + i * 1000.0;
            sortedData.emplace_back(id, "Phone " + std::to_string(i + 1), "Brand", "OS",
                                    price * 0.8, price, 10, "Maker", "Specs");
        }

        // Cây AVL nạp tăng dần (trường hợp từng làm suy biến BST thường)
        AVL<PhonePriceKey, Phone> sortedTree;
        for (const auto& p : sortedData) {
            sortedTree.insert(PhonePriceKey{p.getSellingPrice(), p.getID()}, p);
        }

        // Cây AVL nạp ngẫu nhiên
        std::vector<Phone> randomizedData = sortedData;
        std::mt19937_64 rng(RANDOM_SEED + n * 31);
        std::shuffle(randomizedData.begin(), randomizedData.end(), rng);
        AVL<PhonePriceKey, Phone> randomTree;
        for (const auto& p : randomizedData) {
            randomTree.insert(PhonePriceKey{p.getSellingPrice(), p.getID()}, p);
        }

        std::vector<PhonePriceKey> queries;
        queries.reserve(DEGENERATE_QUERIES);
        std::uniform_int_distribution<int> dist(0, n - 1);
        for (int q = 0; q < DEGENERATE_QUERIES; ++q) {
            int idx = dist(rng);
            queries.push_back(PhonePriceKey{sortedData[idx].getSellingPrice(), sortedData[idx].getID()});
        }

        // Đo tra cứu trên AVL nạp ngẫu nhiên
        std::vector<double> balancedTimes;
        for (int run = 0; run < NUM_RUNS; ++run) {
            auto start = std::chrono::high_resolution_clock::now();
            volatile int found = 0;
            for (const auto& k : queries) {
                const Phone* p = randomTree.search(k);
                if (p != nullptr) found = found + 1;
            }
            auto end = std::chrono::high_resolution_clock::now();
            double durUs = std::chrono::duration<double, std::micro>(end - start).count();
            balancedTimes.push_back(durUs / DEGENERATE_QUERIES);
        }
        BenchmarkStat balancedStat = computeStats(balancedTimes);

        // Đo tra cứu trên AVL nạp tăng dần
        std::vector<double> sortedTimes;
        for (int run = 0; run < NUM_RUNS; ++run) {
            auto start = std::chrono::high_resolution_clock::now();
            volatile int found = 0;
            for (const auto& k : queries) {
                const Phone* p = sortedTree.search(k);
                if (p != nullptr) found = found + 1;
            }
            auto end = std::chrono::high_resolution_clock::now();
            double durUs = std::chrono::duration<double, std::micro>(end - start).count();
            sortedTimes.push_back(durUs / DEGENERATE_QUERIES);
        }
        BenchmarkStat sortedStat = computeStats(sortedTimes);

        csv << "AVL_Balance_Lookup,AVL_RandomOrder," << n << ",N/A," << randomTree.getHeight() << ",N/A,"
            << NUM_RUNS << "," << DEGENERATE_QUERIES << ","
            << std::fixed << std::setprecision(5) << balancedStat.mean << ","
            << balancedStat.stddev << ",O(log N)\n";
        csv << "AVL_Balance_Lookup,AVL_SortedAscOrder," << n << ",N/A," << sortedTree.getHeight() << ",N/A,"
            << NUM_RUNS << "," << DEGENERATE_QUERIES << ","
            << std::fixed << std::setprecision(5) << sortedStat.mean << ","
            << sortedStat.stddev << ",O(log N) tu can bang\n";

        std::cout << "  N = " << std::setw(5) << n
                  << " | AVL Ngau nhien (h=" << randomTree.getHeight() << "): " << std::setw(7) << std::fixed << std::setprecision(4) << balancedStat.mean << " us/q (±" << balancedStat.stddev << ")"
                  << " | AVL Tang dan (h=" << sortedTree.getHeight() << "): " << std::setw(7) << std::fixed << std::setprecision(4) << sortedStat.mean << " us/q (±" << sortedStat.stddev << ")"
                  << " | Ty le: " << std::setw(5) << std::fixed << std::setprecision(2) << (sortedStat.mean / balancedStat.mean) << "x\n";
    }

    // -------------------------------------------------------------------------
    // PHẦN 4: ĐO THỜI GIAN CHÈN (INSERTION / PUSH_BACK)
    // -------------------------------------------------------------------------
    std::cout << "\n>>> [PHAN 4] Do thoi gian chen (Tao moi moi run, chen N phan tu, chia N x 10 runs)\n";

    for (int n : N_SIZES) {
        std::mt19937_64 rng(RANDOM_SEED + n * 43);
        std::uniform_real_distribution<double> priceDist(10000000.0, 100000000.0);

        std::vector<Phone> dataset;
        dataset.reserve(n);
        for (int i = 0; i < n; ++i) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "PHN-%06d", i + 1);
            double selPrice = priceDist(rng);
            dataset.emplace_back(buf, "Model " + std::to_string(i + 1), "BrandX", "OS_X",
                                 selPrice * 0.8, selPrice, 10, "MakerX", "Specs");
        }

        // 4.a: Vector push_back (mỗi run tạo cấu trúc mới, chèn N phần tử, chia cho N)
        std::vector<double> vecPushTimes;
        for (int run = 0; run < NUM_RUNS; ++run) {
            Vector<Phone> testV;
            auto start = std::chrono::high_resolution_clock::now();
            for (const auto& p : dataset) {
                testV.push_back(p);
            }
            auto end = std::chrono::high_resolution_clock::now();
            double durUs = std::chrono::duration<double, std::micro>(end - start).count();
            vecPushTimes.push_back(durUs / n);
        }
        BenchmarkStat vecPushStat = computeStats(vecPushTimes);

        // 4.b: BST insert (mỗi run tạo cấu trúc mới, chèn N phần tử, chia cho N)
        std::vector<double> bstInsertTimes;
        for (int run = 0; run < NUM_RUNS; ++run) {
            AVL<PhonePriceKey, Phone> testTree;
            auto start = std::chrono::high_resolution_clock::now();
            for (const auto& p : dataset) {
                testTree.insert(PhonePriceKey{p.getSellingPrice(), p.getID()}, p);
            }
            auto end = std::chrono::high_resolution_clock::now();
            double durUs = std::chrono::duration<double, std::micro>(end - start).count();
            bstInsertTimes.push_back(durUs / n);
        }
        BenchmarkStat bstInsertStat = computeStats(bstInsertTimes);

        csv << "Insertion,Vector_push_back," << n << ",N/A,N/A,N/A," << NUM_RUNS << "," << n << ","
            << std::fixed << std::setprecision(5) << vecPushStat.mean << ","
            << vecPushStat.stddev << ",O(1) amortized\n";
        csv << "Insertion,AVL_insert," << n << ",N/A,N/A,N/A," << NUM_RUNS << "," << n << ","
            << std::fixed << std::setprecision(5) << bstInsertStat.mean << ","
            << bstInsertStat.stddev << ",O(log N)\n";

        std::cout << "  N = " << std::setw(6) << n
                  << " | Vector push_back: " << std::setw(7) << std::fixed << std::setprecision(4) << vecPushStat.mean << " us/item (±" << vecPushStat.stddev << ")"
                  << " | AVL insert: " << std::setw(7) << std::fixed << std::setprecision(4) << bstInsertStat.mean << " us/item (±" << bstInsertStat.stddev << ")\n";
    }

    csv.close();
    std::cout << "\n==================================================================\n";
    std::cout << "Ket qua thuc nghiem da ghi tai: " << csvPath << "\n";
    std::cout << "==================================================================\n";
    return 0;
}
