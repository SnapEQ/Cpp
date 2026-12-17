#pragma once

#include <iosfwd>

class Text {
    private:

        struct TextBuffer;
        TextBuffer* buffer_;
        void release();
        void detach();

    public:

        class ElemRef {

            private:
                Text& text_;
                int idx_;

            public:
                ElemRef(Text& text, int idx);
                operator char() const;
                ElemRef& operator=(const char val);
                ElemRef& operator=(const ElemRef& other);
        };

        Text();
        Text(const char* chars);
        Text(const Text& other);
        Text& operator=(const Text& other);
        ~Text();

        int length() const;
        int refCount() const;
        void toUpper();
        bool sharesWith(const Text& other) const;
        const char* c_str() const;
        Text substr(int pos, int len) const;
        char operator[](int idx) const;
        ElemRef operator[](int idx);
        Text& operator+=(const Text& other);
        Text& operator+=(const char value);
};

Text operator+(const Text& lhs, const Text& rhs);
bool operator==(const Text& lhs, const Text& rhs);
bool operator!=(const Text& lhs, const Text& rhs);
bool operator<(const Text& lhs, const Text& rhs);
std::ostream& operator<<(std::ostream&, const Text&);
std::istream& operator>>(std::istream&, Text&);
