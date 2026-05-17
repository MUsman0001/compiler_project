#pragma once

#include <string>
#include <vector>

namespace mini {

struct SourceError {
    std::string message;
    int line = 0;
    int column = 0;
};

class ErrorReporter {
public:
    void error(const std::string& msg, int line = 0, int column = 0);
    void warning(const std::string& msg, int line = 0, int column = 0);
    bool hasErrors() const { return !errors_.empty(); }
    const std::vector<SourceError>& errors() const { return errors_; }
    const std::vector<SourceError>& warnings() const { return warnings_; }
    void printAll() const;
    void clear();

private:
    std::vector<SourceError> errors_;
    std::vector<SourceError> warnings_;
};

}  // namespace mini
