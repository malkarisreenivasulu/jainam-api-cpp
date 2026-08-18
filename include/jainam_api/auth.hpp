#pragma once

#include <string>

namespace jainam {

/// Build the Jainam browser authorization URL.
std::string login_url(const std::string& app_code,
                      const std::string& base_url = "https://protrade.jainam.in/");

/// Return SHA-256(user_id + auth_code + api_secret).
std::string checksum(const std::string& user_id,
                     const std::string& auth_code,
                     const std::string& api_secret);

/// Apply SHA-256 twice using the hexadecimal first digest.
std::string double_sha256(const std::string& value);

}  // namespace jainam
