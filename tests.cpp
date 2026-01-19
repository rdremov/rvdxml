#include "rvdxml.h"

#include <cassert>
#include <chrono>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>

class MyBuilder : public rvdxml::Builder {
    std::vector<rvdxml::Range> stack_;

public:
    void beginTag(const rvdxml::Range& r) override {
        stack_.push_back(r);
    }
    void endTag(const rvdxml::Range& r) override {
        assert(r.cmp(stack_.back()));
        stack_.pop_back();
    }
    void append(const rvdxml::Range& r) override {
    }
    void appendAttrib(const rvdxml::Range& n, const rvdxml::Range& v) override {
    }
};
/*
static void diff(const Dependency& dep1, const Dependency& dep2) {
    auto miss = [](const char* desc, const auto& c1, const auto& c2) {
        std::cout << desc << ": " << c1.size() << std::endl;
        int ii = 0;
        for (const auto& c : c2) {
            auto i1 = c1.find(c);
            if (c1.end() != i1) {
                const auto& d1 = i1->depends;
                const auto& d2 = c.depends;
                int jj = 0;
                for (const auto& d : d2) {
                    if (d1.end() == d1.find(d))
                        std::cout << ++ii << ". missing dependency " << d << std::endl;
                }
            }
            else
                std::cout << ++ii << ". missing component " << c.name << std::endl;
        }
    };

    miss("dep1", dep1.components_, dep2.components_);
    miss("dep2", dep2.components_, dep1.components_);
}
*/
class Elapsed {
    std::chrono::time_point<std::chrono::steady_clock> start;

public:
    Elapsed() {start = std::chrono::steady_clock::now();}
    double sec() const {return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();}
};

#include <windows.h>
#include <psapi.h>
class MemUse {
    size_t start_;
    static size_t capture() {
        PROCESS_MEMORY_COUNTERS pmc;
        GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));
        return pmc.WorkingSetSize;
    }
public:
    MemUse() {start_ = capture();}
    void diff() { std::cout << "  allocated " << (capture() - start_) << " bytes" << std::endl; }
};

const char* textXml = R"(
<?xml version="1.0" encoding="UTF-8"?>
    <description>
        <!-- CDATA section for raw text, including XML-like content -->
        <![CDATA[
            This gadget is amazing! It handles complex math:
            <formula>a^2 + b^2 = c^2</formula>
            And supports HTML: <div>Hello World</div>
            The parser won't break on these tags!
        ]]>
    </description>
  <library>
  <book id="book1" available="true">
    <title>
      <![CDATA[The Lord of the Rings <Fellowship>]]>
    </title>
    <author>J.R.R. Tolkien</author>
    <year>1954</year>
    <price currency="USD"/> <!-- Empty element with an attribute -->
    <description>
      <![CDATA[A classic fantasy epic! & Copy; 2026]]>
    </description>
    <publisher/> <!-- Another empty element -->
  </book>

  <book id="book2" available="false">
    <title>Dune</title>
    <author>Frank Herbert</author
    <year>1965</year>
    <price currency="USD">15.99</price>
  </book>
</library>
)";

int main() {
    MemUse mu;
    Elapsed elapsed;
    MyBuilder builder;
    rvdxml::Parser parser(builder);
    parser.parse(textXml);
    mu.diff();
    return 0;
}
