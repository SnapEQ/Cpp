#include <cmath>
#include <ostream>
#include <stdexcept>
#include <string>
#include "Poly.h"

// Every stub throws, so TestPoly.cpp reports it as FAIL instead of crashing.
// Remove the throwNotImplemented(...) line when you implement a function.
[[noreturn]] static void throwNotImplemented(const char* function) {
    throw std::logic_error(std::string(function) + " is not implemented");
}

static double* allocateData(int size) {
    double* data = new double[size];

    for (int i = 0; i < size; ++i) {
        data[i] = 0.0;
    }

    return data;
}

static void freeData(double* data) {
    delete[] data;
}

struct Poly::PolyBuffer {
    double* data;
    int size;
    int refCount;

    PolyBuffer(int nsize)
        : data(nullptr), size(nsize), refCount(1)
    {
        if (size < 1) {
            throw std::out_of_range("Index out of range");
        }

        data = allocateData(size);
    }

    ~PolyBuffer() {
        freeData(data);
    }

    PolyBuffer(const PolyBuffer&) = delete;
    PolyBuffer& operator=(const PolyBuffer& other) = delete;

};

// ===================== CoeffRef =====================

Poly::CoeffRef::CoeffRef(Poly& poly, int exponent) 
    : poly_(poly), exponent_(exponent){
}

Poly::CoeffRef::operator double() const {
    return static_cast<const Poly&>(poly_)[exponent_];
}

Poly::CoeffRef& Poly::CoeffRef::operator=(double value) {
    poly_.detach(exponent_ + 1);
    poly_.buffer_->data[exponent_] = value;
    return *this;
}

Poly::CoeffRef& Poly::CoeffRef::operator=(const CoeffRef& other) {
    return *this = static_cast<double>(other);
}

Poly::CoeffRef& Poly::CoeffRef::operator+=(double value) {
    return *this = static_cast<double>(*this) + value;
}

Poly::CoeffRef& Poly::CoeffRef::operator-=(double value) {
    return *this = static_cast<double>(*this) - value;
}

// ===================== Poly =====================

void Poly::release() {
    if (--buffer_->refCount == 0) {
        delete buffer_;
    }
}

void Poly::detach(int minSize) {
    if(buffer_->refCount == 1 && buffer_->size >= minSize) {
        return;
    }

    int newSize = buffer_->size > minSize ? buffer_->size : minSize;
    PolyBuffer* copy = new PolyBuffer(newSize);

    for (int i = 0; i < buffer_->size; ++i) {
        copy->data[i] = buffer_->data[i];
    }

    release();
    buffer_ = copy;
}

Poly::Poly()
    : buffer_(new PolyBuffer(1)){
}

Poly::Poly(double constant)
    : buffer_(new PolyBuffer(1)){
    buffer_->data[0] = constant;
}

Poly::Poly(const Poly& other) 
    : buffer_(other.buffer_){

    ++buffer_->refCount;
}

Poly& Poly::operator=(const Poly& other) {
    ++other.buffer_->refCount;
    release();
    buffer_ = other.buffer_;

    return *this;
}

// A destructor must not throw (it would call std::terminate), so this stub is just empty.
Poly::~Poly() {
    release();
}

int Poly::degree() const {
    for (int i = buffer_->size -1; i > 0; --i) {
        if (buffer_->data[i] != 0.0) {
            return i;
        }
    }

    return 0;
}

double Poly::operator[](int exponent) const {

    if (exponent < 0) {
        throw std::out_of_range("Index out of range");
    }

    if (exponent >= buffer_->size) {
        return 0;
    }

    return buffer_->data[exponent];
}

Poly::CoeffRef Poly::operator[](int exponent) {
    if (exponent < 0) throw std::out_of_range("Index out of range");
    return CoeffRef(*this, exponent);
}

double Poly::operator()(double x) const {
    double res = 0.0;

    for (int i = 0; i < buffer_->size; ++i) {
        res += (*this)[i] * pow(x, i); 
    }

    return res;
}

Poly Poly::operator+(const Poly& rhs) const {
    Poly res = *this;
    res += rhs;

    return res;
}

Poly Poly::operator-(const Poly& rhs) const {
    Poly res = *this;
    res.detach(rhs.buffer_->size);

    for (int i = 0; i < rhs.buffer_->size; ++i) {
        res[i] -= rhs.buffer_->data[i];
    }

    return res;
}

Poly Poly::operator*(const Poly& rhs) const {

    Poly res;
    res.detach(buffer_->size + rhs.buffer_->size - 1);

    for (int i = 0; i < buffer_->size; ++i) {
        for (int j = 0; j < rhs.buffer_->size; ++j) {
            res.buffer_->data[i + j] += buffer_->data[i] * rhs.buffer_->data[j];
        }
    }

    return res;
}

Poly& Poly::operator+=(const Poly& rhs) {

    detach(rhs.buffer_->size);

    for(int i = 0; i < rhs.buffer_->size; ++i) {
        buffer_->data[i] += rhs.buffer_->data[i];
    }

    return *this;
}

Poly& Poly::operator*=(const Poly& rhs) {
    return *this = *this * rhs;
}

bool Poly::operator==(const Poly& rhs) const {
    if (sharesWith(rhs)) {
        return true;
    }

    int size = buffer_->size > rhs.buffer_->size ? buffer_->size : rhs.buffer_->size;

    for (int i = 0; i < size; i++) {
        if ((*this)[i] != rhs[i]) {
            return false;
        }
    }

    return true;
}

bool Poly::operator!=(const Poly& rhs) const {
    return !(*this == rhs);
}

int Poly::refCount() const {
    return buffer_->refCount;
}

bool Poly::sharesWith(const Poly& other) const {
    return buffer_ == other.buffer_;
}

std::ostream& operator<<(std::ostream& out, const Poly& poly) {
    bool first = true;

    for (int i = poly.degree(); i >= 0; --i) {
        double coeff = poly[i];
        if (coeff == 0.0) {
            continue;
        }
        if (!first && coeff > 0) {
            out << '+';
        }
        out << coeff;
        if (i == 1) {
            out << 'x';
        } else if (i > 1) {
            out << "x^" << i;
        }
        first = false;
    }

    if (first) {
        out << 0;
    }

    return out;
}
