#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include "Stack.h"

// Every stub throws, so TestStack.cpp reports it as FAIL instead of crashing.
// Remove the throwNotImplemented(...) line when you implement a function.
[[noreturn]] static void throwNotImplemented(const char* function) {
    throw std::logic_error(std::string(function) + " is not implemented");
}

static int* allocateMem(int size) {
    if (size <= 0) {
        throw std::out_of_range("Index out of range");
    }
    int* res = new int[size];

    return res;
}

static void freeMem(int* ptr) {
    delete[] ptr;
}

struct Stack::StackBuffer{
    int* data_;
    int size_;
    int top_;
    int refCount_;


    StackBuffer(int size)
    : data_(nullptr), size_(size), top_(0), refCount_(1) {
        if (size < 1) {
            throw std::out_of_range("Index out of range");
        }

        data_ = allocateMem(size_);
    }

    ~StackBuffer() {
        freeMem(data_);
    }

    StackBuffer(const StackBuffer&) = delete;
    StackBuffer& operator=(const StackBuffer& other) = delete;
};

void Stack::detach(int minSize) {
    if (buffer_->refCount_ == 1 && buffer_->size_ >= minSize) {
        return;
    }

    int newSize = buffer_->size_ > minSize ? buffer_->size_ : minSize;
    StackBuffer* copy = new StackBuffer(newSize);

    for (int i = 0; i < buffer_->top_; ++i) {
        copy->data_[i] = buffer_->data_[i];
    }
 
    copy->top_ = buffer_->top_;

    release();

    buffer_ = copy;
}


// ===================== ElemRef =====================

Stack::ElemRef::ElemRef(Stack& stack, int index)
    : stack_(stack), idx_(index){
}

Stack::ElemRef::operator int() const {
    return stack_.buffer_->data_[idx_];
}

Stack::ElemRef& Stack::ElemRef::operator=(int value) {
    stack_.detach(stack_.buffer_->size_);
    stack_.buffer_->data_[idx_] = value;
    return *this;
}

Stack::ElemRef& Stack::ElemRef::operator=(const ElemRef& other) {
    return *this = static_cast<int>(other);
}

Stack::ElemRef& Stack::ElemRef::operator+=(int value) {
    stack_.detach(stack_.buffer_->size_);
    stack_.buffer_->data_[idx_] += value;
    return *this;
}

Stack::ElemRef& Stack::ElemRef::operator-=(int value) {
    stack_.detach(stack_.buffer_->size_);
    stack_.buffer_->data_[idx_] -= value;
    return *this;
}

Stack::ElemRef& Stack::ElemRef::operator++() {
    return *this += 1;
}

int Stack::ElemRef::operator++(int) {
    int old = *this;
    *this += 1;
    return old;
}

// ===================== Stack =====================

void Stack::release() {
    if (--buffer_->refCount_ == 0) {
        delete buffer_;
    }
}

Stack::Stack()
    : buffer_(new StackBuffer(1)){
}

Stack::Stack(const Stack& other)
    : buffer_(other.buffer_)
{
    ++buffer_->refCount_;
}

Stack& Stack::operator=(const Stack& other) {
    ++other.buffer_->refCount_;
    release();
    buffer_ = other.buffer_;

    return *this;
}

// A destructor must not throw (it would call std::terminate), so this stub is just empty.
Stack::~Stack() {
    release();
}

void Stack::push(int value) {
    int newSize = buffer_->top_ == buffer_->size_ ? buffer_->size_*2 : buffer_->size_;
    detach(newSize);
    buffer_->data_[buffer_->top_++] = value;
}

int Stack::pop() {
    if (buffer_->top_ == 0) {
        throw std::underflow_error("Stack underflow");
    }

    int res = buffer_->data_[buffer_->top_-1];


    detach(buffer_->size_);
    buffer_->top_--;

    return res;
}

int Stack::top() const {
    if (buffer_->top_ == 0) {
        throw std::underflow_error("Stack underflow");
    }


    return buffer_->data_[buffer_->top_-1];
}

bool Stack::isEmpty() const {
    return buffer_->top_ == 0 ? true : false;
}

int Stack::size() const {
    return buffer_->top_;
}

void Stack::clear() {
    detach(1);
    buffer_->top_ = 0;
}

int Stack::operator[](int index) const {
    if (index < 0 || index >= buffer_->top_) {
        throw std::out_of_range("Index out of range");
    }

    return buffer_->data_[index];
}

Stack::ElemRef Stack::operator[](int index) {
    if (index < 0 || index >= buffer_->top_) {
        throw std::out_of_range("Index out of range");
    }

    return ElemRef(*this, index);
}

Stack Stack::operator+(const Stack& rhs) const {
    Stack res = *this;
    res += rhs;
    return res;
}

Stack& Stack::operator+=(const Stack& rhs) {
    Stack keep = rhs;
    int count = keep.buffer_->top_;
    for (int i = 0; i < count; ++i) {
        push(keep.buffer_->data_[i]);
    }

    return *this;
}

bool Stack::operator==(const Stack& rhs) const {

    if (buffer_->top_ != rhs.buffer_->top_) {
        return false;
    }

    for (int i = 0; i < buffer_->top_; ++i) {
        if (buffer_->data_[i] != rhs.buffer_->data_[i]) {
            return false;
        }
    }

    return true;
}

bool Stack::operator!=(const Stack& rhs) const {
    return !(*this == rhs);
}

int Stack::refCount() const {
    return buffer_->refCount_;
}

bool Stack::sharesWith(const Stack& other) const {
    return buffer_ == other.buffer_;
}

std::ostream& operator<<(std::ostream& out, const Stack& stack) {
    out<<"[";
    for (int i = 0; i < stack.buffer_->top_; ++i) {
        if (i + 1 == stack.buffer_->top_) {
            out<<stack.buffer_->data_[i];
        } else {
            out<<stack.buffer_->data_[i]<<", ";
        }
    }
    out<<"]";
    return out;
}

std::istream& operator>>(std::istream& in, Stack& stack) {

    int numOfElem = 0;
    Stack result;

    if (!(in>>numOfElem)) {
        throw std::runtime_error("Incorrect file format");
    }

    if (numOfElem < 0) {
        throw std::runtime_error("First number cannot be negative");
    }

    for (int i = 0; i < numOfElem; ++i) {
        int val;
        if (!(in >> val)) {
            throw std::runtime_error("Cannot read number");
        }
        result.push(val);
    }

    stack = result;
    return in;
}
