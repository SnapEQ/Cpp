#pragma once

#include <iosfwd>

// DO NOT change the public interface - TestPoly.cpp depends on it.
// You MAY add anything to the private sections (members, helper methods, nested structs).

class Poly {

    private:
        struct PolyBuffer;
        PolyBuffer* buffer_;
        void release();
        void detach(int minSize);

    public:

        class CoeffRef {

            private:
                Poly& poly_;
                int exponent_;

            public:
                CoeffRef(Poly& poly, int exponent);

                operator double() const;
                CoeffRef& operator=(double value);
                CoeffRef& operator=(const CoeffRef& other);
                CoeffRef& operator+=(double value);
                CoeffRef& operator-=(double value);
        };

        Poly();
        Poly(double constant);
        Poly(const Poly& other);
        Poly& operator=(const Poly& other);
        ~Poly();

        int degree() const;
        double operator[](int exponent) const;
        CoeffRef operator[](int exponent);
        double operator()(double x) const;

        Poly operator+(const Poly& rhs) const;
        Poly operator-(const Poly& rhs) const;
        Poly operator*(const Poly& rhs) const;
        Poly& operator+=(const Poly& rhs);
        Poly& operator*=(const Poly& rhs);

        bool operator==(const Poly& rhs) const;
        bool operator!=(const Poly& rhs) const;

        int refCount() const;
        bool sharesWith(const Poly& other) const;

        friend std::ostream& operator<<(std::ostream& out, const Poly& poly);
};
