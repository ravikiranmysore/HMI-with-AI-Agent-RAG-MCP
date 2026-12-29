#pragma once

// Lightweight drop-in subset of GoogleTest used automatically on memory-limited
// Windows/MinGW builds when USE_GTEST=OFF. CI and Linux/macOS use real GoogleTest.

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testing {

struct TestFailure {
    std::string file;
    int line = 0;
    std::string message;
};

inline std::vector<TestFailure>& currentFailures() {
    static std::vector<TestFailure> f;
    return f;
}

class Test {
public:
    virtual ~Test() = default;
    virtual void SetUp() {}
    virtual void TearDown() {}
    virtual void TestBody() = 0;
};

struct TestEntry {
    std::string suite;
    std::string name;
    Test* (*factory)();
};

inline std::vector<TestEntry>& registry() {
    static std::vector<TestEntry> r;
    return r;
}

inline int registerTest(const char* suite, const char* name, Test* (*factory)()) {
    registry().push_back({suite, name, factory});
    return 0;
}

struct StreamSink {
    template <typename T>
    StreamSink& operator<<(const T&) { return *this; }
};

inline void addFailure(const char* file, int line, const std::string& msg) {
    currentFailures().push_back({file, line, msg});
}

template <typename A, typename B>
void expectEq(const char* file, int line, const char* exprA, const char* exprB, const A& a, const B& b) {
    if (!(a == b)) {
        std::ostringstream os;
        os << "Expected " << exprA << " == " << exprB;
        addFailure(file, line, os.str());
    }
}

inline void expectFloatEq(const char* file, int line, const char* exprA, const char* exprB, float a, float b) {
    if (!(std::fabs(a - b) <= 1e-5F)) {
        std::ostringstream os;
        os << "Expected " << exprA << " (" << a << ") ~= " << exprB << " (" << b << ")";
        addFailure(file, line, os.str());
    }
}

inline void expectBool(const char* file, int line, const char* expr, bool val, bool expected) {
    if (val != expected) {
        std::ostringstream os;
        os << "Expected " << expr << " to be " << (expected ? "true" : "false");
        addFailure(file, line, os.str());
    }
}

inline int runAll() {
    int passed = 0;
    int failed = 0;
    for (const auto& entry : registry()) {
        currentFailures().clear();
        Test* t = entry.factory();
        t->SetUp();
        t->TestBody();
        t->TearDown();
        delete t;
        if (currentFailures().empty()) {
            std::cout << "[  PASS  ] " << entry.suite << "." << entry.name << '\n';
            ++passed;
        } else {
            std::cout << "[  FAIL  ] " << entry.suite << "." << entry.name << '\n';
            for (const auto& f : currentFailures()) {
                std::cout << "           " << f.file << ":" << f.line << ": " << f.message << '\n';
            }
            ++failed;
        }
    }
    std::cout << passed << " of " << (passed + failed) << " unit tests passed\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace testing

#define TEST_F(fixture, test_name)                                                   \
    class fixture##_##test_name##_Test : public fixture {                            \
    public:                                                                          \
        void TestBody() override;                                                    \
    };                                                                               \
    static int fixture##_##test_name##_reg = ::testing::registerTest(                \
        #fixture, #test_name, []() -> ::testing::Test* {                             \
            return new fixture##_##test_name##_Test();                               \
        });                                                                          \
    void fixture##_##test_name##_Test::TestBody()

#define EXPECT_EQ(a, b) (::testing::expectEq(__FILE__, __LINE__, #a, #b, (a), (b)), ::testing::StreamSink{})
#define EXPECT_FLOAT_EQ(a, b) (::testing::expectFloatEq(__FILE__, __LINE__, #a, #b, (a), (b)), ::testing::StreamSink{})
#define EXPECT_TRUE(x) (::testing::expectBool(__FILE__, __LINE__, #x, static_cast<bool>(x), true), ::testing::StreamSink{})
#define EXPECT_FALSE(x) (::testing::expectBool(__FILE__, __LINE__, #x, static_cast<bool>(x), false), ::testing::StreamSink{})

int main() {
    return ::testing::runAll();
}
