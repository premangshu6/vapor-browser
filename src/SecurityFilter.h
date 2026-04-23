#ifndef SECURITY_FILTER_H_
#define SECURITY_FILTER_H_

#include <string>
#include <vector>

class SecurityFilter {
public:
    SecurityFilter();
    bool ShouldBlockUrl(const std::string& url);

private:
    std::vector<std::string> blocked_domains_;
};

#endif // SECURITY_FILTER_H_
