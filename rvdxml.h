#pragma once

namespace rvdxml {

constexpr bool white(char c) {return c == ' ' || c == '\t' || c == '\n' || c == '\r';}
constexpr bool between(char c, char from, char to) {return c >= from && c <= to;}
constexpr bool digit(char c) {return between(c, '0', '9');}
constexpr bool alpha(char c) {return between(c, 'A', 'Z') || between(c, 'a', 'z');}
constexpr bool nameaplha(char c) {return alpha(c) || c == '_' || c == ':';}
constexpr void skip_whites(const char* &p) {while(white(*p)) ++p;}

struct Range {
    const char* from;
    const char* to;

    size_t len() const {return to - from;}

    bool cmp(const Range& r) const {
        if (this == &r)
            return true;
        if (len() != r.len())
            return false;
        auto p = from;
        auto q = r.from;
        while (p != to) {
            if (*p != *q)
                return false;
            ++p, ++q;
        }
        return true;
    }

    bool cmp(const char* s) const {
        auto p = from;
        while (p != to) {
            if (*p != *s)
                return false;
            ++p, ++s;
        }
        return *s == '\0';
    }
};

struct Builder {
    virtual ~Builder() {}
    virtual void beginTag(const Range&) = 0;
    virtual void endTag(const Range&) = 0;
    virtual void append(const Range&) = 0;
    virtual void appendAttrib(const Range&, const Range&) = 0;
};

class Parser {
    Builder& build_;
    const char* ptr_{};

    inline bool name(bool& second) {
        auto c = *ptr_;
        if (second)
            return nameaplha(c) || digit(c) || c == '-' || c == '.';
        second = true;
        return nameaplha(c);
    }
    
    inline void blank() {
        skip_whites(ptr_);
    }

    Range parseName() {
        Range r = {ptr_};
        bool second{};
        while (name(second))
            ++ptr_;
        r.to = ptr_;
        return r;        
    }

    Range parseValue(char stop) {
        Range r{ptr_};
        while (*ptr_ && *ptr_ != stop) // for now
            ++ptr_;
        r.to = ptr_;
        return r;
    }

    void parseContent() {
        auto r = parseValue('<');
        skip_whites(r.from);
        if (r.len())
            build_.append(r);
    }

    void parseAttribs() {
        blank();
        while (*ptr_ != '>' && *ptr_ != '/') {
            auto n = parseName();
            blank();
            ++ptr_; // =
            blank();
            char q = *ptr_++; // ' or "
            auto v = parseValue(q);
            ptr_++; // ' or "
            blank();
            build_.appendAttrib(n, v);
        }
    }
    
    void parseBOM() {
        if (*ptr_ == '\xEF')
            ptr_ += 3; // utf8
    }

    void parseDecl() {
        ptr_ += 3; // xml
        while (*ptr_ != '?')
            ++ptr_; // for now
        ptr_ += 2; // ?>
    }

    void parseCDATA() {
        ptr_ += 6; // "CDATA["
        auto p = ptr_;
        while (p[0] != ']' || p[1] != ']')
            ++p;
        Range r{ptr_, p};
        if (r.len())
            build_.append(r);
        ptr_ = p + 3; // ]]>
    }

    void parseComment() {
        ptr_ += 2; // --
        while (ptr_[0] != '-' || ptr_[1] != '-')
            ++ptr_; // for now
        ptr_ += 3; // -->
    }

    void parseEnd() {
        blank();
        auto name = parseName();
        build_.endTag(name);
        ++ptr_; // >
    }

    void parseBegin() {
        blank();
        auto name = parseName();
        build_.beginTag(name);
        parseAttribs();
        if (*ptr_ == '/') {
            build_.endTag(name);
            ++ptr_; // /
        }
        ++ptr_; // >
    }

public:
    Parser(Builder& b) : build_(b) {}
    
    void parse(const char* xml) {
        ptr_ = xml;
        parseBOM();
        while (*ptr_) {
            if (*ptr_ == '<') {
                ++ptr_;
                if (*ptr_ == '?')
                    ++ptr_, parseDecl();
                else if (*ptr_ == '!') {
                    ++ptr_;
                    if (*ptr_ == '[')
                        ++ptr_, parseCDATA();
                    else
                        parseComment();
                } else if (*ptr_ == '/')
                    ++ptr_, parseEnd();
                else
                    parseBegin();
            } else
                parseContent();
        }
    }
};

} //namespace rvdxml
