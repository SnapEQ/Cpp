#include <stdexcept>
#include <vector>
#include <cstring>
#include <cctype>
#include <algorithm>
#include <iostream>
#include "Text.h"

struct Text::TextBuffer {
    std::vector<char> data_;
    int refCount_;

    TextBuffer(const std::vector<char>& data)
        : data_(data), refCount_(1) {}

    ~TextBuffer(){}

    TextBuffer(const TextBuffer& other) = delete;
    TextBuffer& operator=(const TextBuffer& other) = delete;
};

void Text::release() {
    if (--buffer_->refCount_ == 0) {
        delete buffer_;
    }
}

void Text::detach() {
    if (buffer_->refCount_ == 1) {
        return;
    }

    TextBuffer* newData = new TextBuffer(buffer_->data_);
    release();
    buffer_ = newData;
}

Text::ElemRef::ElemRef(Text& text, int idx)
    : text_(text), idx_(idx) {}

Text::ElemRef::operator char() const {
    return text_.buffer_->data_[idx_];
}

Text::ElemRef& Text::ElemRef::operator=(const char val) {
    text_.detach();
    text_.buffer_->data_[idx_] = val;
    return *this;
}

Text::ElemRef& Text::ElemRef::operator=(const ElemRef& other) {
    return *this = static_cast<char>(other);
}

Text::Text()
: Text(""){
}

Text::Text(const char* chars)
: buffer_(new TextBuffer(std::vector<char>(chars, chars+std::strlen(chars)+1))) {}

Text::Text(const Text& other) {
    buffer_ = other.buffer_;
    buffer_->refCount_++;
}

Text& Text::operator=(const Text& other) {
    ++other.buffer_->refCount_;
    release();
    buffer_ = other.buffer_;
    return *this;
}

Text::~Text() {
    release();
}

int Text::length() const {
    return buffer_->data_.size()-1;
}

int Text::refCount() const {
    return buffer_->refCount_;
}

void Text::toUpper() {
    detach();
    for (size_t i = 0; i < buffer_->data_.size() - 1; i++) {
        char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(buffer_->data_[i])));
        buffer_->data_[i] = upper;
    }
}

bool Text::sharesWith(const Text &other) const{
    return buffer_ == other.buffer_;
}

const char* Text::c_str() const {
    return buffer_->data_.data();
}

Text Text::substr(int pos, int len) const {
    Text res;

    if (pos < 0 || pos > length() || len < 0) {
        throw std::out_of_range("Index out of range");
    }

    int endIdx = pos+len >= buffer_->data_.size()-1 ? buffer_->data_.size()-2 : pos+len-1;
    for (int i = pos; i <= endIdx; ++i) {
        res += buffer_->data_[i];
    }

    return res;
}

char Text::operator[](int idx) const {
    if (idx < 0 || idx >= length()) {
        throw std::out_of_range("Out of range");
    }
    return buffer_->data_[idx];
}

Text::ElemRef Text::operator[](int idx) {
    if (idx < 0 || idx >= length()) {
        throw std::out_of_range("Out of range");
    }
    return ElemRef(*this, idx);
}

Text& Text::operator+=(const Text& other) {
    Text keep = other;
    detach();
    std::vector<char>& data = buffer_->data_;
    data.pop_back();
    data.insert(data.end(), keep.buffer_->data_.begin(), keep.buffer_->data_.end());
    return *this;
}

Text& Text::operator+=(const char value) {
    detach();
    buffer_->data_.back() = value;
    buffer_->data_.push_back('\0');
    return *this;
}

Text operator+(const Text& lhs, const Text& rhs) {
    Text res = lhs;
    res += rhs;

    return res;
}

bool operator==(const Text& lhs, const Text& rhs) {
    if (lhs.sharesWith(rhs)) {
        return true;
    }

    if (lhs.length() != rhs.length()) {
        return false;
    }

    for (int i = 0; i < lhs.length(); i++) {
        if (lhs[i] != rhs[i]) {
            return false;
        }
    }

    return true;
}

bool operator!=(const Text& lhs, const Text& rhs) {
    return !(lhs == rhs); 
}

bool operator<(const Text& lhs, const Text& rhs) {
    int n = std::min(lhs.length(), rhs.length());
    for (int i = 0; i < n; ++i) {
        if (lhs[i] != rhs[i]) {
            return lhs[i] < rhs[i];
        }
    }

    return lhs.length() < rhs.length();
}

std::ostream& operator<<(std::ostream& out, const Text& text) {
      out << text.c_str();
      return out;
}

