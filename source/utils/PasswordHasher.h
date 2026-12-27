#ifndef PASSWORDHASHER_H
#define PASSWORDHASHER_H

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <string>
#include "../core/Vector.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

/**
 * @file PasswordHasher.h
 * @brief Hạ tầng băm và xác thực mật khẩu chuẩn công nghiệp dùng thư viện OpenSSL (`libcrypto`) — KHÔNG tự chế thuật toán.
 *
 * Cơ chế bảo mật mật mã học:
 *  - Thuật toán: PBKDF2-HMAC-SHA256 (`PKCS5_PBKDF2_HMAC` + `EVP_sha256()`) với 600.000 vòng lặp
 *    (đạt khuyến nghị OWASP cho PBKDF2-SHA256) nhằm chống tấn công vét cạn (brute-force / GPU cracking).
 *  - Salt ngẫu nhiên 16 byte sinh bằng bộ sinh số ngẫu nhiên mật mã CSPRNG (`RAND_bytes`),
 *    khóa dẫn xuất 32 byte (256-bit) giúp chống tấn công rainbow table và hash trùng giữa các tài khoản.
 *  - Phòng thủ kênh bên & rò rỉ bộ nhớ: so sánh chuỗi băm ở thời gian hằng số (`CRYPTO_memcmp`)
 *    chống timing attack, xóa sạch buffer khóa dẫn xuất sau khi dùng bằng `OPENSSL_cleanse`,
 *    và chặn ngưỡng vòng lặp `[1.000, 10.000.000]` để tránh DoS khi bản ghi bị sửa bất thường.
 *  - Định dạng lưu tệp an toàn với parser phân tách `|`, `,`, `;`:
 *        pbkdf2-sha256$<số vòng lặp>$<salt hex>$<hash hex>
 *  - Tương thích ngược & nâng cấp dần: hỗ trợ `matchesLegacyPlaintext()` để xác thực một lần
 *    tài khoản cũ lưu dạng rõ rồi nâng cấp sang PBKDF2, và `needsRehash()` khi tăng số vòng lặp chuẩn.
 */
namespace PasswordHasher {

constexpr const char* kScheme = "pbkdf2-sha256";
constexpr int kIterations = 600000;
constexpr std::size_t kSaltBytes = 16;
constexpr std::size_t kHashBytes = 32;
// Giới hạn biên số vòng lặp để chặn bản ghi bị giả mạo gây treo ứng dụng (DoS) hoặc suy yếu bảo mật
constexpr long kMaxAcceptedIterations = 10000000;
constexpr long kMinAcceptedIterations = 1000;

// Các hàm nội bộ chuyển đổi hex, phân tích chuỗi băm và gọi API dẫn xuất khóa OpenSSL
namespace detail {

// Mã hóa mảng byte nhị phân sang chuỗi thập lục phân chữ thường
inline std::string toHex(const unsigned char* data, std::size_t length) {
    static const char digits[] = "0123456789abcdef";
    std::string out;
    out.reserve(length * 2);
    for (std::size_t i = 0; i < length; ++i) {
        out.push_back(digits[data[i] >> 4]);
        out.push_back(digits[data[i] & 0x0F]);
    }
    return out;
}

inline int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

// Giải mã chuỗi thập lục phân sang mảng byte; trả về false nếu độ dài lẻ hoặc chứa ký tự không hợp lệ
inline bool fromHex(const std::string& text, Vector<unsigned char>& out) {
    if (text.empty() || text.size() % 2 != 0) return false;
    out.clear();
    out.reserve(text.size() / 2);
    for (std::size_t i = 0; i < text.size(); i += 2) {
        const int hi = hexValue(text[i]);
        const int lo = hexValue(text[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<unsigned char>((hi << 4) | lo));
    }
    return true;
}

struct Parsed {
    long iterations = 0;
    Vector<unsigned char> salt;
    Vector<unsigned char> hash;
};

// Phân tích "pbkdf2-sha256$iter$salthex$hashhex"; false nếu không đúng định dạng
inline bool parse(const std::string& stored, Parsed& out) {
    const std::string prefix = std::string(kScheme) + "$";
    if (stored.compare(0, prefix.size(), prefix) != 0) return false;

    const std::size_t iterEnd = stored.find('$', prefix.size());
    if (iterEnd == std::string::npos) return false;
    const std::size_t saltEnd = stored.find('$', iterEnd + 1);
    if (saltEnd == std::string::npos) return false;
    if (stored.find('$', saltEnd + 1) != std::string::npos) return false;

    const std::string iterText = stored.substr(prefix.size(), iterEnd - prefix.size());
    if (iterText.empty() || iterText.size() > 9) return false;
    for (char c : iterText) {
        if (c < '0' || c > '9') return false;
    }
    out.iterations = std::strtol(iterText.c_str(), nullptr, 10);
    if (out.iterations < kMinAcceptedIterations || out.iterations > kMaxAcceptedIterations) return false;

    if (!fromHex(stored.substr(iterEnd + 1, saltEnd - iterEnd - 1), out.salt)) return false;
    if (!fromHex(stored.substr(saltEnd + 1), out.hash)) return false;
    return out.salt.size() >= 8 && out.hash.size() == kHashBytes;
}

// Dẫn xuất khóa mật mã từ mật khẩu + salt bằng hàm chuẩn OpenSSL PBKDF2-HMAC-SHA256
inline bool derive(const std::string& password, const Vector<unsigned char>& salt,
                   long iterations, unsigned char* out, std::size_t outLength) {
    return PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
                             salt.data(), static_cast<int>(salt.size()),
                             static_cast<int>(iterations), EVP_sha256(),
                             static_cast<int>(outLength), out) == 1;
}

} // namespace detail

// Kiểm tra chuỗi lưu trữ đã đúng định dạng hash PBKDF2-HMAC-SHA256 hợp lệ hay chưa
inline bool isHashed(const std::string& stored) {
    detail::Parsed parsed;
    return detail::parse(stored, parsed);
}

/**
 * @brief Băm mật khẩu bằng PBKDF2-HMAC-SHA256 (600.000 vòng) kèm salt 16 byte từ CSPRNG `RAND_bytes`,
 *        sau đó xóa sạch buffer khóa dẫn xuất trên stack bằng `OPENSSL_cleanse`.
 * @return Chuỗi `pbkdf2-sha256$<iter>$<salt>$<hash>`, hoặc chuỗi rỗng nếu OpenSSL lỗi
 *         (bên gọi PHẢI coi chuỗi rỗng là thất bại, tuyệt đối không lưu mật khẩu dạng rõ thay thế).
 */
inline std::string hash(const std::string& password) {
    if (password.empty()) return "";

    Vector<unsigned char> salt(kSaltBytes, 0);
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1) return "";

    unsigned char derived[kHashBytes];
    if (!detail::derive(password, salt, kIterations, derived, kHashBytes)) return "";

    std::string result = std::string(kScheme) + "$" + std::to_string(kIterations) + "$" +
                         detail::toHex(salt.data(), salt.size()) + "$" +
                         detail::toHex(derived, kHashBytes);
    OPENSSL_cleanse(derived, sizeof(derived));
    return result;
}

/**
 * @brief Xác thực mật khẩu với chuỗi hash đã lưu bằng so sánh thời gian hằng số (`CRYPTO_memcmp`)
 *        chống timing attack và xóa sạch buffer dẫn xuất bằng `OPENSSL_cleanse`.
 *        Chỉ chấp nhận định dạng hash chuẩn; mật khẩu legacy plaintext KHÔNG khớp tại hàm này.
 */
inline bool verify(const std::string& password, const std::string& stored) {
    if (password.empty()) return false;
    detail::Parsed parsed;
    if (!detail::parse(stored, parsed)) return false;

    unsigned char derived[kHashBytes];
    if (!detail::derive(password, parsed.salt, parsed.iterations, derived, kHashBytes)) return false;
    const bool match = CRYPTO_memcmp(derived, parsed.hash.data(), kHashBytes) == 0;
    OPENSSL_cleanse(derived, sizeof(derived));
    return match;
}

// Trả về true nếu chuỗi hash hợp lệ nhưng có số vòng lặp thấp hơn `kIterations` (nên băm lại sau khi đăng nhập thành công)
inline bool needsRehash(const std::string& stored) {
    detail::Parsed parsed;
    return detail::parse(stored, parsed) && parsed.iterations < kIterations;
}

// Đối chiếu mật khẩu với giá trị legacy plaintext bằng `CRYPTO_memcmp` (chỉ phục vụ di trú tài khoản cũ);
// chuỗi rỗng hoặc chuỗi đã ở định dạng hash luôn trả về false.
inline bool matchesLegacyPlaintext(const std::string& password, const std::string& stored) {
    if (password.empty() || stored.empty() || isHashed(stored)) return false;
    if (password.size() != stored.size()) return false;
    return CRYPTO_memcmp(password.data(), stored.data(), stored.size()) == 0;
}

} // namespace PasswordHasher

#endif // PASSWORDHASHER_H

