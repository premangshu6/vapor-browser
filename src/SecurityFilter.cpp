#include "SecurityFilter.h"

SecurityFilter::SecurityFilter() {
    // In a real product, we would load and parse EasyList.txt here.
    // For this demonstration, we hardcode common tracker/ad patterns
    // to prove the network interception layer works.
    blocked_domains_ = {
        "google-analytics.com",
        "doubleclick.net",
        "adservice.google.com",
        "facebook.net/en_US/fbevents.js",
        "googlesyndication.com",
        "ads.twitter.com",
        "scorecardresearch.com",
        // Anti-Malware / Crypto-Miner Blocklist
        "coin-hive.com",
        "minemytraffic.com",
        "crypto-loot.com",
        "malware-domain.example",
        "phishing-site.example",
        "trackersimulator.org"
    };
}

bool SecurityFilter::ShouldBlockUrl(const std::string& url) {
    for (const auto& domain : blocked_domains_) {
        if (url.find(domain) != std::string::npos) {
            return true;
        }
    }
    return false;
}
