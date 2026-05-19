#include "ai_bridge.h"
#include <curl/curl.h>
#include <sstream>
#include <iostream>

static size_t writeCallback(void* contents, size_t size, size_t nmemb, std::string* out) {
    out->append((char*)contents, size * nmemb);
    return size * nmemb;
}

AIBridge::AIBridge(const std::string& api_url) : base_url_(api_url) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

bool AIBridge::isServerReachable() {
    try { return performPost("/health", "{}").find("ok") != std::string::npos; }
    catch (...) { return false; }
}

AIResult AIBridge::analyzeTransaction(const Transaction& tx) {
    std::ostringstream j;
    j << "{\"symbol\":\"" << tx.symbol << "\","
      << "\"price\":"     << tx.price    << ","
      << "\"quantity\":"  << tx.quantity << ","
      << "\"value\":"     << tx.value    << ","
      << "\"side\":\""    << tx.side     << "\"}";

    AIResult r{0.0, false, 0.0, ""};
    try {
        std::string resp = performPost("/analyze", j.str());

        auto getDouble = [&](const std::string& key) -> double {
            auto pos = resp.find("\"" + key + "\":");
            if (pos == std::string::npos) return 0.0;
            pos += key.size() + 3;
            return std::stod(resp.substr(pos, resp.find_first_of(",}", pos) - pos));
        };

        r.anomaly_score   = getDouble("anomaly_score");
        r.sentiment_score = getDouble("sentiment");
        r.is_anomaly      = r.anomaly_score > 0.6;

        auto ep = resp.find("\"explanation\":\"");
        if (ep != std::string::npos) {
            ep += 15;
            auto end = resp.find("\"", ep);
            if (end != std::string::npos) r.explanation = resp.substr(ep, end - ep);
        }
    } catch (const std::exception& e) {
        std::cerr << "[AIBridge] " << e.what() << "\n";
    }
    return r;
}

double AIBridge::getMarketSentiment() {
    try {
        std::string resp = performPost("/sentiment", "{}");
        auto pos = resp.find("\"score\":");
        if (pos == std::string::npos) return 0.0;
        pos += 8;
        return std::stod(resp.substr(pos, resp.find_first_of(",}", pos) - pos));
    } catch (...) { return 0.0; }
}

std::string AIBridge::explainRisk(const Transaction& tx, double var_pct,
                                   double anomaly_score,
                                   const std::vector<std::string>& comp_alerts) {
    std::ostringstream alerts_json;
    alerts_json << "[";
    for (size_t i = 0; i < comp_alerts.size(); ++i) {
        alerts_json << "\"" << comp_alerts[i] << "\"";
        if (i + 1 < comp_alerts.size()) alerts_json << ",";
    }
    alerts_json << "]";

    std::ostringstream j;
    j << "{\"symbol\":\""         << tx.symbol        << "\","
      << "\"price\":"             << tx.price         << ","
      << "\"quantity\":"          << tx.quantity      << ","
      << "\"value\":"             << tx.value         << ","
      << "\"side\":\""            << tx.side          << "\","
      << "\"var_pct\":"           << var_pct          << ","
      << "\"anomaly_score\":"     << anomaly_score    << ","
      << "\"compliance_alerts\":" << alerts_json.str() << "}";

    try {
        std::string resp = performPost("/explain", j.str());
        auto pos = resp.find("\"report\":\"");
        if (pos == std::string::npos) return "";
        pos += 10;
        return resp.substr(pos, resp.find("\"}", pos) - pos);
    } catch (...) { return ""; }
}

std::string AIBridge::performPost(const std::string& endpoint, const std::string& body) {
    CURL* curl = curl_easy_init();
    if (!curl) throw std::runtime_error("curl init failed");

    std::string response;
    std::string url = base_url_ + endpoint;

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL,           url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS,     body.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER,     headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,  writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA,      &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT,        8L);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK) throw std::runtime_error(curl_easy_strerror(res));
    return response;
}
